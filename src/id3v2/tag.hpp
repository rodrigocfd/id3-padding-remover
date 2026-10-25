#pragma once
#include "frame.hpp"

namespace id3v2 {

	class Tag final {
	private:
		Tag() = default;
		Tag(const Tag&) = delete;
		Tag& operator=(const Tag&) = delete; // non-copyable
	public:
		Tag(Tag&&) = default;
		Tag& operator=(Tag&&) = default; // movable

		static [[nodiscard]] lib::Res<Tag> new_load(lib::StrVw filePath);
		static [[nodiscard]] lib::Res<Tag> new_parse(lib::VecVw<BYTE> src);
	private:
		lib::Res<size_t> parse_header(lib::VecVw<BYTE> src);
		lib::Res<void> parse_frames(lib::VecVw<BYTE> src);
		static bool is_mp3_magic(lib::VecVw<BYTE> src);

	public:
		[[nodiscard]] constexpr size_t mp3_offset() const             { return _mp3Offset; }
		[[nodiscard]] constexpr size_t padding() const                { return _padding; }
		[[nodiscard]] Tag clone() const;
		[[nodiscard]] lib::Vec<BYTE> serialize() const;
		[[nodiscard]] lib::Res<void> save_to_file(lib::StrVw filePath);
		void delete_frames_by_name4(lib::StrVw name4);
		void delete_replay_gain_frames();
		[[nodiscard]] constexpr const lib::Vec<Frame>& frames() const { return _frames; }
		[[nodiscard]] constexpr lib::Vec<Frame>& frames()             { return _frames; }
		[[nodiscard]] const Frame* frame_by_name4(lib::StrVw name4) const;
		[[nodiscard]] Frame* frame_by_name4(lib::StrVw name4)         { return const_cast<Frame*>(lib::as_const(*this).frame_by_name4(name4)); }
		[[nodiscard]] bool has_apic_frame() const                     { return frame_by_name4(L"APIC") != nullptr; }
		[[nodiscard]] const WCHAR* replay_gain_status() const;

	private:
		size_t _mp3Offset = 0;
		size_t _padding = 0;
		lib::Vec<Frame> _frames{};
	};

	[[nodiscard]] const Frame* same_frame_across_all_tags(lib::StrVw name4, lib::VecVw<Tag> tags);
	[[nodiscard]] const BodyPicture* same_apic_frame_across_all_tags(lib::VecVw<Tag> tags);

}
