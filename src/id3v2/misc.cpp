#include "misc.hpp"
using namespace id3v2;
using lib::Res;
using lib::Str;
using lib::StrVw;
using lib::Vec;
using lib::VecVw;

constexpr WORD BOM_BE = 0xfeff;
constexpr WORD BOM_LE = 0xfffe;

const WCHAR* misc::fmt_pictype(PicType picType) {
	switch (picType) {
	using enum PicType;
		case other:                return L"Other";
		case file_icon_png_32:     return L"32x32 pixels 'file icon' (PNG only)";
		case file_icon_other:      return L"Other file icon";
		case cover_front:          return L"Cover (front)";
		case cover_back:           return L"Cover (back)";
		case leaflet:              return L"Leaflet page";
		case cd_label_side:        return L"Media (e.g. label side of CD)";
		case lead_artist:          return L"Lead artist/lead performer/soloist";
		case artist:               return L"Artist/performer";
		case conductor:            return L"Conductor";
		case band:                 return L"Band/Orchestra";
		case composer:             return L"Composer";
		case lyricist:             return L"Lyricist/text writer";
		case rec_location:         return L"Recording Location";
		case during_recording:     return L"During recording";
		case during_performance:   return L"During performance";
		case movie_capture:        return L"Movie/video screen capture";
		case bright_coloured_fish: return L"A bright coloured fish";
		case illustration:         return L"Illustration";
		case band_logo:            return L"Band/artist logotype";
		case publisher_logo:       return L"Publisher/Studio logotype";
		default:                   return L"UNKNOWN PIC TYPE"; // should never happen
	}
}

Res<Encoding> misc::parse_enc(VecVw<BYTE> &src) {
	const Encoding enc = static_cast<Encoding>(src[0]);
	if (enc != Encoding::iso88591 && enc != Encoding::unicode) [[unlikely]] {
		return lib::make_err<Encoding>(lib::str::fmt(L"Unknown encoding: %u.", enc));
	}
	src = src.sub(1); // advance source
	return lib::make_ok<Encoding>(enc);
}

Str misc::parse_str(Encoding enc, VecVw<BYTE> &src) {
	switch (enc) {
	using enum Encoding;
		case iso88591: return parse_str_iso88591(src);
		case unicode:  return parse_str_unicode(src); // test: Cazuza - Ideologia
		default:       return lib::str::fmt(L"Unknown parsing encoding: %u.", enc); // should never happen
	}
}

Str misc::parse_str_iso88591(VecVw<BYTE> &src) {
	if (src.is_empty())
		return {};

	const size_t idxNull = src.find(0x00);
	const size_t nChars = lib::min(idxNull, src.size());
	const bool hasNull = idxNull != lib::NPOS;

	Str buf{};
	if (nChars) {
		buf.buf_reserve(nChars + 1);
		for (size_t i = 0; i < nChars; ++i)
			buf.append(src[i]); // brute force conversion
	}

	src = src.sub(nChars + (hasNull ? 1 : 0)); // advance source
	return buf;
}

Str misc::parse_str_unicode(VecVw<BYTE> &src) {
	VecVw<WORD> wsrc{reinterpret_cast<const WORD*>(src.ptr()), src.size() / sizeof(WORD)}; // will discard an odd byte
	if (wsrc.is_empty())
		return {};

	bool isLE = true; // default
	size_t szBom = 0; // in bytes
	if (wsrc[0] == BOM_BE || wsrc[0] == BOM_LE) { // we have a BOM
		szBom = 1 * sizeof(WORD);
		isLE = wsrc[0] == BOM_LE;
		wsrc = wsrc.sub(1); // skip BOM
	}

	if (wsrc.is_empty())
		return {};

	const size_t idxNull = wsrc.find(0x0000);
	const size_t nChars = lib::min(idxNull, src.size());
	const bool hasNull = idxNull != lib::NPOS;

	Str buf{};
	if (nChars) {
		buf.buf_reserve(nChars + 1);
		for (size_t i = 0; i < nChars; ++i) {
			const WORD ch = wsrc[i];
			const WORD parsedCh = isLE ? MAKEWORD(HIBYTE(ch), LOBYTE(ch)) : ch;
			buf.append(parsedCh);
		}
	}

	src = src.sub(szBom + (nChars + (hasNull ? 1 : 0)) * sizeof(WORD)); // advance source
	return buf;
}

Encoding misc::serialize_str_enc(StrVw s) {
	for (auto &&ch : s) {
		if (ch > 0xff)
			return Encoding::unicode;
	}
	return Encoding::iso88591;
}

Encoding misc::serialize_str_enc(StrVw s1, StrVw s2) {
	Encoding e1 = serialize_str_enc(s1);
	if (e1 == Encoding::unicode)
		return e1;
	return serialize_str_enc(s2);
}

size_t misc::serialize_str_len(Encoding enc, StrVw s, NullT nullT) {
	size_t szNull = (nullT == NullT::no) ? 0 : 1; // terminating null, if requested
	switch (enc) {
	using enum Encoding;
		case iso88591: return s.len() + szNull;
		case unicode:  return (1 + s.len() + szNull) * sizeof(WORD); // plus BOM
		default:       return 0; // should never happen
	}
}

void misc::serialize_str(Encoding enc, Vec<BYTE> &dest, StrVw s, NullT nullT) {
	if (enc == Encoding::unicode)
		dest.append(LOBYTE(BOM_LE), HIBYTE(BOM_LE)); // BOM bytes; we serialize as little-endian

	for (auto &&ch : s) { // each char, no terminating null
		switch (enc) {
		case Encoding::iso88591:
			dest.append(static_cast<BYTE>(ch));
			break;
		case Encoding::unicode:
			dest.append(LOBYTE(ch), HIBYTE(ch)); // little-endian
		}
	}

	if (nullT == NullT::yes) { // terminating null, if requested
		dest.append(0x00);
		if (enc == Encoding::unicode)
			dest.append(0x00);
	}
}

Res<DWORD> misc::parse_dword_be(VecVw<BYTE> src) {
	if (src.size() < sizeof(DWORD)) [[unlikely]] {
		return lib::make_err<DWORD>( lib::str::fmt(L"DWORD BR cannot be read from %u bytes.", src.size()) );
	}
	return lib::make_ok<DWORD>( MAKELONG(MAKEWORD(src[3], src[2]), MAKEWORD(src[1], src[0])) );
}

void misc::serialize_dword_be(Vec<BYTE> &dest, DWORD num) {
	dest.append(HIBYTE(HIWORD(num)));
	dest.append(LOBYTE(HIWORD(num)));
	dest.append(HIBYTE(LOWORD(num)));
	dest.append(LOBYTE(LOWORD(num)));
}

DWORD misc::syncsafe_enc(DWORD num) {
	DWORD out = 0, mask = 0x7f;
	while (mask ^ 0x7fff'ffff) {
		out = num & ~mask;
		out <<= 1;
		out |= num & mask;
		mask = ((mask + 1) << 8) - 1;
		num = out;
	}
	return out;
}

DWORD misc::syncsafe_dec(DWORD num) {
	DWORD out = 0, mask = 0x7f00'0000;
	while (mask) {
		out >>= 1;
		out |= num & mask;
		mask >>= 8;
	}
	return out;
}
