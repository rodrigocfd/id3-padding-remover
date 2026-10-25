#include "body.hpp"
using namespace id3v2;
using lib::Ptr;
using lib::Res;
using lib::Str;
using lib::StrVw;
using lib::Vec;
using lib::VecVw;

Res<BodyText> BodyText::parse(VecVw<BYTE> src) {
	Res<Encoding> resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return resEnc.map_err<BodyText>();
	}

	BodyText obj{};
	obj.text = misc::parse_str(resEnc.ok_ref(), src);
	return lib::make_ok<BodyText>(lib::move(obj));
}

BodyText BodyText::from_simple_text(StrVw simpleText) {
	BodyText obj{};
	obj.text = simpleText;
	return obj;
}

Ptr<Body> BodyText::clone() const {
	BodyText cloned{};
	cloned.text = text;
	return lib::make_ptr<BodyText>(lib::move(cloned));
}

size_t BodyText::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(text);
	size_t szText = misc::serialize_str_len(enc, text, misc::NullT::yes);
	return 1 + szText;
}

void BodyText::serialize(Vec<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(text);
	dest.append(static_cast<BYTE>(enc));
	misc::serialize_str(enc, dest, text, misc::NullT::yes);
}


Res<BodyUserText> BodyUserText::parse(VecVw<BYTE> src) {
	Res<Encoding> resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return resEnc.map_err<BodyUserText>();
	}

	BodyUserText obj{};
	obj.descr = misc::parse_str(resEnc.ok_ref(), src);
	obj.text = misc::parse_str(resEnc.ok_ref(), src);
	return lib::make_ok<BodyUserText>(lib::move(obj));
}

Ptr<Body> BodyUserText::clone() const {
	BodyUserText cloned{};
	cloned.descr = descr;
	cloned.text = text;
	return lib::make_ptr<BodyUserText>(lib::move(cloned));
}

size_t BodyUserText::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	size_t szText = misc::serialize_str_len(enc, text, misc::NullT::yes);
	return 1 + szDescr + szText;
}

void BodyUserText::serialize(lib::Vec<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	dest.append(static_cast<BYTE>(enc));
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	misc::serialize_str(enc, dest, text, misc::NullT::yes);
}


BodyBinary BodyBinary::parse(lib::VecVw<BYTE> src) {
	BodyBinary obj{};
	obj.bin = src;
	return obj;
}

Ptr<Body> BodyBinary::clone() const {
	BodyBinary cloned{};
	cloned.bin = bin;
	return lib::make_ptr<BodyBinary>(lib::move(cloned));
}

void BodyBinary::serialize(lib::Vec<BYTE> &dest) const {
	dest.append_vec(bin);
}


Res<BodyComment> BodyComment::parse(VecVw<BYTE> src) {
	Res<Encoding> resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return resEnc.map_err<BodyComment>();
	}

	BodyComment obj{};
	obj.lang3 = misc::parse_str_iso88591(src);
	obj.descr = misc::parse_str(resEnc.ok_ref(), src);
	obj.text = misc::parse_str(resEnc.ok_ref(), src);
	if (obj.text.is_empty()) // if no text, we actually have no descr
		obj.text = lib::move(obj.descr);
	return lib::make_ok<BodyComment>(lib::move(obj));
}

BodyComment BodyComment::from_simple_text(StrVw simpleText) {
	BodyComment obj{};
	obj.lang3 = L"eng";
	obj.text = simpleText;
	return obj;
}

Ptr<Body> BodyComment::clone() const {
	BodyComment cloned{};
	cloned.lang3 = lang3;
	cloned.descr = descr;
	cloned.text = text;
	return lib::make_ptr<BodyComment>(lib::move(cloned));
}

size_t BodyComment::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	size_t szText = misc::serialize_str_len(enc, text, misc::NullT::yes);
	return 1 + 3 + szDescr + szText;
}

void BodyComment::serialize(Vec<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	dest.append(static_cast<BYTE>(enc));
	misc::serialize_str(Encoding::iso88591, dest, lang3, misc::NullT::no);
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	misc::serialize_str(enc, dest, text, misc::NullT::yes);
}


Res<BodyPicture> BodyPicture::parse(VecVw<BYTE> src) {
	Res<Encoding> resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return resEnc.map_err<BodyPicture>();
	}

	BodyPicture obj{};
	obj.mime = misc::parse_str_iso88591(src);
	obj.picType = static_cast<PicType>(src[0]);
	src = src.sub(1);
	obj.descr = misc::parse_str(resEnc.ok_ref(), src);
	obj.bin = src;
	return lib::make_ok<BodyPicture>(lib::move(obj));
}

BodyPicture BodyPicture::from_pic(VecVw<BYTE> binData, StrVw mimeType) {
	BodyPicture obj{};
	obj.mime = mimeType;
	obj.picType = PicType::cover_front;
	obj.bin = binData;
	return obj;
}

Ptr<Body> BodyPicture::clone() const {
	BodyPicture cloned{};
	cloned.mime = mime;
	cloned.picType = picType;
	cloned.descr = descr;
	cloned.bin = bin;
	return lib::make_ptr<BodyPicture>(lib::move(cloned));
}

Str BodyPicture::as_simple_text() const {
	return lib::str::fmt(L"%s %s %s",
		id3v2::misc::fmt_pictype(picType),
		mime,
		lib::str::fmt_bytes(bin.size()));
}

size_t BodyPicture::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(descr);
	size_t szMime = misc::serialize_str_len(Encoding::iso88591, mime, misc::NullT::yes);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	return 1 + szMime + 1 + szDescr + bin.size();
}

void BodyPicture::serialize(Vec<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(descr);
	dest.append(static_cast<BYTE>(enc));
	misc::serialize_str(Encoding::iso88591, dest, mime, misc::NullT::yes);
	dest.append(static_cast<BYTE>(picType));
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	dest.append_vec(bin);
}


Res<BodyGeob> BodyGeob::parse(VecVw<BYTE> src) {
	Res<Encoding> resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return resEnc.map_err<BodyGeob>();
	}

	BodyGeob obj{};
	obj.mime = misc::parse_str_iso88591(src);
	obj.fileName = misc::parse_str(resEnc.ok_ref(), src);
	obj.descr = misc::parse_str(resEnc.ok_ref(), src);
	obj.encObj = src;
	return lib::make_ok<BodyGeob>(lib::move(obj));
}

Ptr<Body> BodyGeob::clone() const {
	BodyGeob cloned{};
	cloned.mime = mime;
	cloned.fileName = fileName;
	cloned.descr = descr;
	cloned.encObj = encObj;
	return lib::make_ptr<BodyGeob>(lib::move(cloned));
}

Str BodyGeob::as_simple_text() const {
	Str buf{};
	buf.buf_reserve(mime.len() + fileName.len() + descr.len() + 20 + 1); // arbitrary

	if (!mime.is_empty())
		buf.append(mime + L" ");
	if (!fileName.is_empty())
		buf.append(fileName + L" ");
	if (!descr.is_empty())
		buf.append(descr + L" ");
	buf.append( lib::str::fmt_bytes(encObj.size()) );
	return buf;
}

size_t BodyGeob::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(fileName, descr);
	size_t szMime = misc::serialize_str_len(Encoding::iso88591, mime, misc::NullT::yes);
	size_t szFileName = misc::serialize_str_len(enc, fileName, misc::NullT::yes);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	return 1 + szMime + szFileName + szDescr + encObj.size();
}

void BodyGeob::serialize(Vec<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(fileName, descr);
	dest.append(static_cast<BYTE>(enc));
	misc::serialize_str(Encoding::iso88591, dest, mime, misc::NullT::yes);
	misc::serialize_str(enc, dest, fileName, misc::NullT::yes);
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	dest.append_vec(encObj);
}
