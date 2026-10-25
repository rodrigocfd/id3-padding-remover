#include "tag.hpp"
using namespace id3v2;
using lib::Arr;
using lib::File;
using lib::FileMap;
using lib::Res;
using lib::StrVw;
using lib::Vec;
using lib::VecVw;

Res<Tag> Tag::new_load(lib::StrVw filePath) {
	FileMap f{};
	if (Res<void> res = f.open_read_only(filePath); !res) [[unlikely]] {
		return res.map_err<Tag>();
	}
	return new_parse(f.view());
}

Res<Tag> Tag::new_parse(VecVw<BYTE> src) {
	Tag obj{};
	if (src.is_empty()) [[unlikely]] {
		return lib::make_ok<Tag>(lib::move(obj)); // this is a new, empty file
	}

	if (Res<size_t> resDeclaredSz = obj.parse_header(src); !resDeclaredSz) [[unlikely]] {
		return resDeclaredSz.map_err<Tag>();
	} else if (resDeclaredSz.ok_ref() == 0) [[unlikely]] {
		return lib::make_ok<Tag>(lib::move(obj)); // MP3 has no ID3v2 tag
	}

	src = src.sub(10); // skip 10-byte tag header
	if (Res<void> resParseF = obj.parse_frames(src); !resParseF) [[unlikely]] {
		return resParseF.map_err<Tag>();
	}

	return lib::make_ok<Tag>(lib::move(obj));
}

Res<size_t> Tag::parse_header(VecVw<BYTE> src) {
	// Check ID3 magic bytes.
	Arr<BYTE, 3> magic{'I', 'D', '3'};
	if (src.sub(0, 3) != magic) [[unlikely]] {
		return lib::make_ok<size_t>(0); // MP3 has no tag
	}

	// Validate tag version 2.3.0.
	Arr<BYTE, 2> tagVer{3, 0};
	if (src.sub(3, 2) != tagVer) [[unlikely]] {
		return lib::make_err<size_t>(
			lib::str::fmt(L"Tag version 2.%u.%u is not supported, only 2.3.0.", src[3], src[4]));
	}

	// Validate unsupported flags.
	if (src[5] & 0b1000'0000) [[unlikely]] {
		return lib::make_err<size_t>(L"Unsynchronised tag not supported.");
	} else if (src[5] & 0b0100'0000) [[unlikely]] {
		return lib::make_err<size_t>(L"Tag extended header not supported.");
	}

	DWORD declaredSize = misc::syncsafe_dec(misc::parse_dword_be(src.sub(6, 4)));
	return lib::make_ok<size_t>(declaredSize + 10); // also count 10-byte tag header
}

Res<void> Tag::parse_frames(VecVw<BYTE> src) {
	_frames.reserve(10); // arbitrary
	_mp3Offset = 10; // start at 10 because src already skipped 10-byte header

	while (!src.is_empty()) { // will be empty if we're parsing a tag without a whole MP3 file
		if (is_mp3_magic(src)) {
			// We found the beginning of the MP3 file, no padding.
			return lib::make_ok<void>();
		}

		if (src[0] == 0x00) {
			// We entered a padding region after all frames.
			// Skip the 1st byte, which is 0x00; don't count last, we're checking 2.
			for (size_t i = 1; i < src.size(); ++i) {
				if (is_mp3_magic(src.sub(i))) {
					_mp3Offset += i;
					_padding = i;
					return lib::make_ok<void>();
				}
			}
			return lib::make_err<void>(L"MP3 offset not found.");
		}

		Res<Frame> resF = Frame::new_parse(src);
		if (!resF) [[unlikely]] {
			return resF.map_err<void>();
		}

		Frame f = resF.ok_move();
		if (f.declared_size() > src.size()) [[unlikely]] { // means the size was serialized with error
			return lib::make_err<void>(lib::str::fmt(
				L"Declared frame size greater than available size: %u vs %u.", f.declared_size(), src.size()));
		}

		_mp3Offset += f.declared_size();
		src = src.sub(f.declared_size());
		_frames.append(lib::move(f));
	}

	return lib::make_ok<void>();
}

bool Tag::is_mp3_magic(VecVw<BYTE> src) {
	// Known magic byte sequences that identify the beginning of a MP3.
	// https://stackoverflow.com/a/7302482/6923555
	// https://en.wikipedia.org/wiki/List_of_file_signatures
	// https://github.com/sindresorhus/file-type/issues/75#issuecomment-320650344

	const BYTE MP3_MAGIC[][2] {
		{0xff, 0xfb}, {0xff, 0xfb}, {0xff, 0xf2}, {0xff, 0xfa}, {0xff, 0xf3},
	};
	for (auto &&magic : MP3_MAGIC) {
		if (memcmp(magic, src.ptr(), 2) == 0)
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
		cloned._frames.append(lib::move(f.clone()));

	return cloned;
}

Vec<BYTE> Tag::serialize() const {
	size_t szTag = 10; // start with 10-byte tag header
	for (auto &&f : _frames)
		szTag += f.serialize_len();

	Vec<BYTE> buf{};
	buf.reserve(szTag);
	misc::serialize_str(Encoding::iso88591, buf, L"ID3", misc::NullT::no);
	buf.append(static_cast<int>(0x03), static_cast<int>(0x00)); // tag version
	buf.append(0x00); // flags
	misc::serialize_dword_be(buf, misc::syncsafe_enc(static_cast<DWORD>(szTag) - 10)); // don't count 10-byte header size

	for (auto &&f : _frames)
		f.serialize(buf);

	return buf;
}

Res<void> Tag::save_to_file(StrVw filePath) {
	File fout{};
	fout.open_rw(filePath);

	Res<Vec<BYTE>> resCurrentContents = fout.read();
	if (!resCurrentContents) [[unlikely]] {
		return resCurrentContents.map_err<void>();
	}
	Vec<BYTE> currentContents = resCurrentContents.ok_move(); // keep the whole file contents

	Res<Tag> resOldTag = Tag::new_parse(currentContents);
	if (!resOldTag) [[unlikely]] {
		return resOldTag.map_err<void>();
	}
	Tag oldTag = resOldTag.ok_move();

	if (Res<void> res = fout.truncate(); !res) [[unlikely]] { // erase all file contents
		return res;
	}

	if (!_frames.is_empty()) [[likely]] {
		if (Res<size_t> res = fout.write(serialize()); !res) [[unlikely]] { // write new tag
			return res.map_err<void>();
		}
	}

	if (!currentContents.is_empty()) [[likely]] {
		VecVw<BYTE> mp3Data{currentContents};
		mp3Data = mp3Data.sub(oldTag.mp3_offset());
		if (Res<size_t> res = fout.write(mp3Data); !res) [[unlikely]] { // write rest of the MP3
			return res.map_err<void>();
		}
	}
	_padding = 0; // we write no padding
	return lib::make_ok<void>();
}

void Tag::delete_frames_by_name4(StrVw name4) {
	_frames.delete_if([name4](const Frame &f) -> bool {
		return f.name4() == name4;
	});
}

void Tag::delete_replay_gain_frames() {
	_frames.delete_if([](const Frame &f) -> bool {
		if (f.name4() == L"TXXX") {
			if (auto pUserText = dynamic_cast<const BodyUserText*>(f.body()); pUserText) [[likely]] {
				return pUserText->descr.starts_with_i(L"replaygain_track_", L"replaygain_album_");
			}
		}
		return false;
	});
}

const Frame* Tag::frame_by_name4(StrVw name4) const {
	size_t idx = _frames.find_if([name4](const Frame &f) -> bool {
		return f.name4() == name4;
	});
	return idx == lib::NPOS ? nullptr : &_frames[idx];
}

const WCHAR* Tag::replay_gain_status() const {
	bool hasTrack = false, hasAlbum = false;
	for (auto &&f : _frames) {
		if (hasTrack && hasAlbum)
			break;

		if (f.name4() == L"TXXX") {
			if (auto b = dynamic_cast<const BodyUserText*>(f.body()); b) {
				if (b->descr.starts_with_i(L"replaygain_track_")) {
					hasTrack = true;
				} else if (b->descr.starts_with_i(L"replaygain_album_")) {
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


const Frame* id3v2::same_frame_across_all_tags(StrVw name4, VecVw<Tag> tags) {
	if (tags.is_empty()) {
		return nullptr; // no tags, no frame
	} else if (tags.size() == 1) {
		return tags[0].frame_by_name4(name4); // only 1 tag, direct query
	}

	const Frame *pFrame0 = tags[0].frame_by_name4(name4); // query the first tag right away
	if (!pFrame0)
		return nullptr; // first tag doesn't have the frame, stop right now

	for (size_t i = 1; i < tags.size(); ++i) { // compare first tag against subsequent tags
		if (const Frame *pFrame = tags[i].frame_by_name4(name4); pFrame) {
			if (pFrame->as_simple_text() != pFrame0->as_simple_text()) { // compare simple text rendering
				return nullptr;
			}
		} else {
			return nullptr; // frame doesn't exist in this posterior tag
		}
	}
	return pFrame0;
}

const BodyPicture* id3v2::same_apic_frame_across_all_tags(VecVw<Tag> tags) {
	if (const Frame *pFrame = same_frame_across_all_tags(L"APIC", tags); pFrame) { // do we have single APIC?
		if (auto pApic = dynamic_cast<const BodyPicture*>(pFrame->body()); pApic) [[likely]] {
			return pApic;
		} else [[unlikely]] {
			return nullptr; // APIC frame without BodyPicture, should never happen
		}
	}
	return nullptr;
}
