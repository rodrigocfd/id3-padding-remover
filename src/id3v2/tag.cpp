#include <algorithm>
#include "tag.h"
using std::array;
using std::expected;
using std::move_only_function;
using std::span;
using std::unexpected;
using std::vector;
using std::wstring;
using namespace id3v2;
namespace path = wd::path;
namespace str = wd::str;

expected<Tag, wstring> Tag::load(wd::StrView mp3Path) {
	auto resRaw = wd::file::read_bytes(mp3Path);
	if (!resRaw) [[unlikely]] {
		return unexpected{str::fmt_err(resRaw.error(), true)};
	}
	return parse(resRaw.value());
}

expected<Tag, wstring> Tag::parse(span<const BYTE> src) {
	Tag obj{};
	if (src.empty()) [[unlikely]] {
		return obj; // this is a new, empty file
	}

	if (auto resDeclaredSz = obj.parse_header(src); !resDeclaredSz) [[unlikely]] {
		return unexpected{std::move(resDeclaredSz.error())};
	} else if (resDeclaredSz.value() == 0) [[unlikely]] {
		return obj; // MP3 has no ID3v2 tag
	}

	src = src.subspan(10); // skip 10-byte tag header
	if (auto resParseF = obj.parse_frames(src); !resParseF) [[unlikely]] {
		return unexpected{std::move(resParseF.error())};
	}

	return obj;
}

expected<size_t, wstring> Tag::parse_header(span<const BYTE> src) {
	// Check ID3 magic bytes.
	array<BYTE, 3> magic{'I', 'D', '3'};
	if (!std::ranges::equal(src.first(3), magic)) [[unlikely]] {
		return 0; // MP3 has no tag
	}

	// Validate tag version 2.3.0.
	array<BYTE, 2> tagVer{3, 0};
	if (!std::ranges::equal(src.subspan(3, 2), tagVer)) [[unlikely]] {
		return unexpected{str::fmt(L"Tag version 2.%u.%u is not supported, only 2.3.0.", src[3], src[4])};
	}

	// Validate unsupported flags.
	if (src[5] & 0b1000'0000) [[unlikely]] {
		return unexpected{L"Unsynchronised tag not supported."};
	} else if (src[5] & 0b0100'0000) [[unlikely]] {
		return unexpected{L"Tag extended header not supported."};
	}

	auto resDeclSize = misc::parse_dword_be(src.subspan(6, 4));
	if (!resDeclSize) [[unlikely]] {
		return unexpected{std::move(resDeclSize.error())};
	}
	return misc::syncsafe_dec(resDeclSize.value()) + 10; // also count 10-byte tag header
}

expected<void, wstring> Tag::parse_frames(span<const BYTE> src) {
	_frames.reserve(10); // arbitrary
	_mp3Offset = 10; // start at 10 because src already skipped 10-byte header

	while (!src.empty()) { // will be empty if we're parsing a tag without a whole MP3 file
		if (is_mp3_magic(src)) {
			// We found the beginning of the MP3 file, no padding.
			return {};
		}

		if (src[0] == 0x00) {
			// We entered a padding region after all frames.
			// Skip the 1st byte, which is 0x00; don't count last, we're checking 2.
			for (size_t i = 1; i < src.size(); ++i) {
				if (is_mp3_magic(src.subspan(i))) {
					_mp3Offset += i;
					_padding = i;
					return {};
				}
			}
			return unexpected{L"MP3 offset not found."};
		}

		auto resF = Frame::parse(src);
		if (!resF) [[unlikely]] {
			return unexpected{std::move(resF.error())};
		}

		Frame f = std::move(*resF);
		if (f.declared_size() > src.size()) [[unlikely]] { // means the size was serialized with error
			return unexpected{str::fmt(
				L"Declared frame size greater than available size: %u vs %u.", f.declared_size(), src.size())};
		}

		_mp3Offset += f.declared_size();
		src = src.subspan(f.declared_size());
		_frames.emplace_back(std::move(f));
	}

	return {};
}

bool Tag::is_mp3_magic(span<const BYTE> src) {
	// Known magic byte sequences that identify the beginning of a MP3.
	// https://stackoverflow.com/a/7302482/6923555
	// https://en.wikipedia.org/wiki/List_of_file_signatures
	// https://github.com/sindresorhus/file-type/issues/75#issuecomment-320650344

	constexpr auto MP3_MAGIC = std::to_array<array<BYTE, 2>>({
		{0xff, 0xfb}, {0xff, 0xfb}, {0xff, 0xf2}, {0xff, 0xfa}, {0xff, 0xf3},
	});
	for (auto &&magic : MP3_MAGIC) {
		if (std::ranges::equal(magic, src.first(2)))
			return true;
	}
	return false;
}

Tag Tag::clone() const {
	Tag cloned{};
	cloned._mp3Offset = _mp3Offset;
	cloned._padding = _padding;

	cloned._frames.reserve(_frames.size());
	for (auto &&f : _frames)
		cloned._frames.emplace_back(f.clone());

	return cloned;
}

vector<BYTE> Tag::serialize() const {
	size_t szTag = 10; // start with 10-byte tag header
	for (auto &&f : _frames)
		szTag += f.serialize_len();

	vector<BYTE> buf{};
	buf.reserve(szTag);
	misc::serialize_str(Encoding::iso88591, buf, L"ID3", misc::NullT::no);
	buf.push_back(static_cast<int>(0x03)); // tag version
	buf.push_back(static_cast<int>(0x00));
	buf.push_back(0x00); // flags
	misc::serialize_dword_be(buf, misc::syncsafe_enc(static_cast<DWORD>(szTag) - 10)); // don't count 10-byte header size

	for (auto &&f : _frames)
		f.serialize(buf);

	return buf;
}

expected<void, wstring> Tag::save_to_file(wd::StrView mp3Path) {
	auto resFout = wd::File::open_rw(mp3Path);
	if (!resFout) [[unlikely]] {
		return unexpected{str::fmt(L"Failed to open MP3 file:\n%s",
			str::fmt_err(resFout.error(), true))};
	}
	wd::File fout = std::move(*resFout);

	auto resCurrentContents = fout.read();
	if (!resCurrentContents) [[unlikely]] {
		return unexpected{str::fmt(L"Failed to read MP3 file:\n%s",
			str::fmt_err(resFout.error(), true))};
	}
	vector<BYTE> currentContents = std::move(*resCurrentContents); // keep the whole file contents

	auto resOldTag = parse(currentContents);
	if (!resOldTag) [[unlikely]] {
		return unexpected{std::move(resOldTag.error())};
	}
	Tag oldTag = std::move(*resOldTag);

	if (auto res = fout.truncate(); !res) [[unlikely]] { // erase all file contents
		return unexpected{str::fmt(L"Failed to truncate MP3 file:\n%s",
			str::fmt_err(resFout.error(), true))};
	}

	if (!_frames.empty()) [[likely]] {
		if (auto res = fout.write(serialize()); !res) [[unlikely]] { // write new tag
			return unexpected{str::fmt(L"Failed to write tag to MP3 file:\n%s",
				str::fmt_err(resFout.error(), true))};
		}
	}

	if (!currentContents.empty()) [[likely]] {
		span<const BYTE> mp3Data{currentContents};
		mp3Data = mp3Data.subspan(oldTag.mp3_offset());
		if (auto res = fout.write(mp3Data); !res) [[unlikely]] { // write rest of the MP3
			return unexpected{str::fmt(L"Failed to write MP3 data to MP3 file:\n%s",
				str::fmt_err(resFout.error(), true))};
		}
	}
	_padding = 0; // we write no padding
	return {};
}

void Tag::delete_frames_by_name4(wd::StrView name4) {
	std::erase_if(_frames, [name4](const Frame &f) {
		return f.name4() == name4;
	});
}

void Tag::delete_replay_gain_frames() {
	std::erase_if(_frames, [](const Frame &f) {
		if (f.name4() == L"TXXX") {
			if (auto pUserText = dynamic_cast<const BodyUserText*>(f.body())) [[likely]] {
				return str::starts_with_i(pUserText->descr, {L"replaygain_track_", L"replaygain_album_"});
			}
		}
		return false;
	});
}

const Frame* Tag::frame_by_name4(wd::StrView name4) const {
	for (auto &&f : _frames) {
		if (f.name4() == name4)
			return &f;
	}
	return nullptr;
}

LPCWSTR Tag::replay_gain_status() const {
	bool hasTrack = false, hasAlbum = false;
	for (auto &&f : _frames) {
		if (hasTrack && hasAlbum)
			break;

		if (f.name4() == L"TXXX") {
			if (auto b = dynamic_cast<const BodyUserText*>(f.body())) {
				if (str::starts_with_i(b->descr, L"replaygain_track_")) {
					hasTrack = true;
				} else if (str::starts_with_i(b->descr, L"replaygain_album_")) {
					hasAlbum = true;
				}
			}
		}
	}

	if (hasTrack && hasAlbum) {
		return L"TA";
	} else if (hasTrack) {
		return L"T";
	} else if (hasAlbum) {
		return L"A";
	} else {
		return L"";
	}
}


const Frame* id3v2::same_frame_across_all_tags(wd::StrView name4, span<const Tag> tags) {
	if (tags.empty()) {
		return nullptr; // no tags, no frame
	} else if (tags.size() == 1) {
		return tags[0].frame_by_name4(name4); // only 1 tag, direct query
	}

	const Frame *pFrame0 = tags[0].frame_by_name4(name4); // query the first tag right away
	if (!pFrame0)
		return nullptr; // first tag doesn't have the frame, stop right now

	for (size_t i = 1; i < tags.size(); ++i) { // compare first tag against subsequent tags
		if (const Frame *pFrame = tags[i].frame_by_name4(name4)) {
			if (pFrame->as_simple_text() != pFrame0->as_simple_text()) { // compare simple text rendering
				return nullptr;
			}
		} else {
			return nullptr; // frame doesn't exist in this posterior tag
		}
	}
	return pFrame0;
}

const BodyPicture* id3v2::same_apic_frame_across_all_tags(span<const Tag> tags) {
	if (const Frame *pFrame = same_frame_across_all_tags(L"APIC", tags)) { // do we have single APIC?
		if (auto pApic = dynamic_cast<const BodyPicture*>(pFrame->body())) [[likely]] {
			return pApic;
		} else [[unlikely]] {
			return nullptr; // APIC frame without BodyPicture, should never happen
		}
	}
	return nullptr;
}

void id3v2::load_tags_async(
	vector<wstring> paths,
	move_only_function<void(expected<vector<TagAndPath>, wstring>)> onDone)
{
	wd::run_new_thread([
		paths = std::move(paths),
		onDone = std::move(onDone)
	]() mutable -> void {
		vector<wstring> mp3s{};
		mp3s.reserve(paths.size()); // arbitrary
		for (auto &&path : paths) {
			if (path::is_dir(path)) {
				for (auto &&subPath : wd::DirIter{path}) { // go only 1 level deep
					if (str::ends_with_i(subPath.path, L".mp3"))
						mp3s.emplace_back(subPath.path);
				}
			} else if (str::ends_with_i(path, L".mp3")) {
				mp3s.emplace_back(path);
			}
		}

		if (mp3s.empty()) [[unlikely]] {
			onDone(unexpected{L"No MP3 files have been selected."}); // no files
			return;
		}

		vector<TagAndPath> tagsAndPaths{};
		tagsAndPaths.reserve(mp3s.size());
		for (auto &&mp3 : mp3s) {
			auto resTag = Tag::load(mp3);
			if (!resTag) [[unlikely]] {
				onDone(unexpected{str::fmt(L"Failed to load:\n%s\n\n%s", mp3, resTag.error())});
				return; // stop on first error
			}
			tagsAndPaths.emplace_back(std::move(*resTag), std::move(mp3));
		}
		onDone(std::move(tagsAndPaths));
	});
}

void id3v2::save_tags_async(
	vector<wstring> paths,
	vector<Tag> tags,
	move_only_function<void(vector<expected<Tag, wstring>>)> onDone)
{
	wd::run_new_thread([
		paths = std::move(paths),
		tags = std::move(tags),
		onDone = std::move(onDone)
	]() mutable -> void {
		vector<expected<Tag, wstring>> results{};
		if (paths.size() != tags.size()) [[unlikely]] {
			auto singleError = unexpected{str::fmt(L"Mismatch paths/tags: %u/%u", paths.size(), tags.size())};
			results.emplace_back(singleError);
			onDone(std::move(results)); // return a single error
			return;
		}

		for (size_t i = 0; i < paths.size(); ++i) {
			if (auto res = tags[i].save_to_file(paths[i]); !res) [[unlikely]] {
				auto tagError = unexpected{str::fmt(L"Failed to save:\n%s\n\n%s", paths[i], res.error())};
				results.emplace_back(tagError); // store error and keep going
			}
			results.emplace_back(std::move(tags[i])); // tag successfully saved
		}
		onDone(std::move(results));
	});
}
