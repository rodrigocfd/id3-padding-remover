#pragma once
#include "../lib/lib.hpp"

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

	enum class Encoding : BYTE { iso88591=0x00, unicode=0x01 };

	namespace misc {
		enum class NullT { no, yes };

		[[nodiscard]] const WCHAR* fmt_pictype(PicType picType);

		[[nodiscard]] lib::Res<Encoding> parse_enc(lib::VecVw<BYTE> &src);
		[[nodiscard]] lib::Str           parse_str(Encoding enc, lib::VecVw<BYTE> &src);
		[[nodiscard]] lib::Str           parse_str_iso88591(lib::VecVw<BYTE> &src);
		[[nodiscard]] lib::Str           parse_str_unicode(lib::VecVw<BYTE> &src);
		[[nodiscard]] Encoding           serialize_str_enc(lib::StrVw s);
		[[nodiscard]] Encoding           serialize_str_enc(lib::StrVw s1, lib::StrVw s2);
		[[nodiscard]] size_t             serialize_str_len(Encoding enc, lib::StrVw s, NullT nullT);
		void                             serialize_str(Encoding enc, lib::Vec<BYTE> &dest, lib::StrVw s, NullT nullT);

		[[nodiscard]] lib::Res<DWORD> parse_dword_be(lib::VecVw<BYTE> src);
		void                          serialize_dword_be(lib::Vec<BYTE> &dest, DWORD num);
		[[nodiscard]] DWORD           syncsafe_enc(DWORD n);
		[[nodiscard]] DWORD           syncsafe_dec(DWORD n);
	}

}
