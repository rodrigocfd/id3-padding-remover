#pragma once
#include "../windlg/lib.h"

namespace id3v2 {

	enum class PicType : BYTE {
		other,
		file_icon_png_32,
		file_icon_other,
		cover_front,
		cover_back,
		leaflet,
		cd_label_side,
		lead_artist,
		artist,
		conductor,
		band,
		composer,
		lyricist,
		rec_location,
		during_recording,
		during_performance,
		movie_capture,
		bright_coloured_fish,
		illustration,
		band_logo,
		publisher_logo,
	};

	enum class Encoding : BYTE { iso88591, unicode };

}


namespace id3v2::misc {
	enum class NullT { no, yes };

	[[nodiscard]] LPCWSTR fmt_pictype(PicType picType);

	[[nodiscard]] std::expected<Encoding, std::wstring> parse_enc(std::span<const BYTE> &src);
	[[nodiscard]] std::wstring parse_str(Encoding enc, std::span<const BYTE> &src);
	[[nodiscard]] std::wstring parse_str_iso88591(std::span<const BYTE> &src);
	[[nodiscard]] std::wstring parse_str_unicode(std::span<const BYTE> &src);
	[[nodiscard]] Encoding     serialize_str_enc(wd::StrView s);
	[[nodiscard]] Encoding     serialize_str_enc(wd::StrView s1, wd::StrView s2);
	[[nodiscard]] size_t       serialize_str_len(Encoding enc, wd::StrView s, NullT nullT);
	void                       serialize_str(Encoding enc, std::vector<BYTE> &dest, wd::StrView s, NullT nullT);

	[[nodiscard]] std::expected<DWORD, std::wstring> parse_dword_be(std::span<const BYTE> src);
	void                serialize_dword_be(std::vector<BYTE> &dest, DWORD num);
	[[nodiscard]] DWORD syncsafe_enc(DWORD n);
	[[nodiscard]] DWORD syncsafe_dec(DWORD n);
}
