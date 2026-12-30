#pragma once
#include "frame.h"

namespace id3v2 {

	class Tag final {
	public:
		Tag(const Tag&) = delete;
		Tag& operator=(const Tag&) = delete; // non-copyable
		Tag(Tag&&) = default;
		Tag& operator=(Tag&&) = default; // movable

		[[nodiscard]] static std::expected<Tag, std::wstring> load(wd::StrView mp3Path);
		[[nodiscard]] static std::expected<Tag, std::wstring> parse(std::span<const BYTE> src);
	private:
		[[nodiscard]] std::expected<size_t, std::wstring> parse_header(std::span<const BYTE> src);
		[[nodiscard]] std::expected<void, std::wstring> parse_frames(std::span<const BYTE> src);
		[[nodiscard]] static bool is_mp3_magic(std::span<const BYTE> src);

	public:
		[[nodiscard]] constexpr size_t mp3_offset() const                { return _mp3Offset; }
		[[nodiscard]] constexpr size_t padding() const                   { return _padding; }
		[[nodiscard]] Tag clone() const;
		[[nodiscard]] std::vector<BYTE> serialize() const;
		[[nodiscard]] std::expected<void, std::wstring> save_to_file(wd::StrView mp3Path);
		void delete_frames_by_name4(wd::StrView name4);
		void delete_replay_gain_frames();
		[[nodiscard]] constexpr const std::vector<Frame>& frames() const { return _frames; }
		[[nodiscard]] constexpr std::vector<Frame>& frames()             { return _frames; }
		[[nodiscard]] const Frame* frame_by_name4(wd::StrView name4) const;
		[[nodiscard]] Frame* frame_by_name4(wd::StrView name4)           { return const_cast<Frame*>(std::as_const(*this).frame_by_name4(name4)); }
		[[nodiscard]] bool has_apic_frame() const                        { return frame_by_name4(L"APIC") != nullptr; }
		[[nodiscard]] LPCWSTR replay_gain_status() const;

	private:
		Tag() = default;
		size_t _mp3Offset = 0;
		size_t _padding = 0;
		std::vector<Frame> _frames{};
	};

	[[nodiscard]] const Frame* same_frame_across_all_tags(wd::StrView name4, std::span<const Tag> tags);
	[[nodiscard]] const BodyPicture* same_apic_frame_across_all_tags(std::span<const Tag> tags);

	struct TagAndPath final {
		Tag tag;
		std::wstring path;
	};
	void load_tags_async(
		std::vector<std::wstring> paths,
		std::move_only_function<void(std::expected<std::vector<TagAndPath>, std::wstring>)> onDone
	);
	void save_tags_async(
		std::vector<std::wstring> paths,
		std::vector<Tag> tags,
		std::move_only_function<void(std::vector<std::expected<Tag, std::wstring>>)> onDone);
}
