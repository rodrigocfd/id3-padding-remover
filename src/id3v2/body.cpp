#include "body.h"
using std::expected;
using std::span;
using std::unexpected;
using std::unique_ptr;
using std::vector;
using std::wstring;
using namespace id3v2;
namespace str = wd::str;

expected<BodyText, wstring> BodyText::parse(span<const BYTE> src) {
	auto resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return unexpected{std::move(resEnc.error())};
	}

	BodyText obj{};
	obj.text = misc::parse_str(resEnc.value(), src);
	return obj;
}

BodyText BodyText::from_simple_text(wd::StrView simpleText) {
	BodyText obj{};
	obj.text = simpleText.sv();
	return obj;
}

unique_ptr<Body> BodyText::clone() const {
	BodyText cloned{};
	cloned.text = text;
	return std::make_unique<BodyText>(std::move(cloned));
}

size_t BodyText::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(text);
	size_t szText = misc::serialize_str_len(enc, text, misc::NullT::yes);
	return 1 + szText;
}

void BodyText::serialize(vector<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(text);
	dest.push_back(static_cast<BYTE>(enc));
	misc::serialize_str(enc, dest, text, misc::NullT::yes);
}


expected<BodyUserText, wstring> BodyUserText::parse(span<const BYTE> src) {
	auto resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return unexpected{std::move(resEnc.error())};
	}

	BodyUserText obj{};
	obj.descr = misc::parse_str(resEnc.value(), src);
	obj.text = misc::parse_str(resEnc.value(), src);
	return obj;
}

unique_ptr<Body> BodyUserText::clone() const {
	BodyUserText cloned{};
	cloned.descr = descr;
	cloned.text = text;
	return std::make_unique<BodyUserText>(std::move(cloned));
}

size_t BodyUserText::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	size_t szText = misc::serialize_str_len(enc, text, misc::NullT::yes);
	return 1 + szDescr + szText;
}

void BodyUserText::serialize(vector<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	dest.push_back(static_cast<BYTE>(enc));
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	misc::serialize_str(enc, dest, text, misc::NullT::yes);
}


BodyBinary BodyBinary::parse(span<const BYTE> src) {
	BodyBinary obj{};
	obj.bin.assign(src.begin(), src.end());
	return obj;
}

unique_ptr<Body> BodyBinary::clone() const {
	BodyBinary cloned{};
	cloned.bin = bin;
	return std::make_unique<BodyBinary>(std::move(cloned));
}

void BodyBinary::serialize(vector<BYTE> &dest) const {
	dest.insert(dest.end(), bin.begin(), bin.end());
}


expected<BodyComment, wstring> BodyComment::parse(span<const BYTE> src) {
	auto resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return unexpected{std::move(resEnc.error())};
	}

	BodyComment obj{};
	obj.lang3 = misc::parse_str_iso88591(src);
	obj.descr = misc::parse_str(resEnc.value(), src);
	obj.text = misc::parse_str(resEnc.value(), src);
	if (obj.text.empty()) // if no text, we actually have no descr
		obj.text = std::move(obj.descr);
	return obj;
}

BodyComment BodyComment::from_simple_text(wd::StrView simpleText) {
	BodyComment obj{};
	obj.lang3 = L"eng";
	obj.text = simpleText.sv();
	return obj;
}

unique_ptr<Body> BodyComment::clone() const {
	BodyComment cloned{};
	cloned.lang3 = lang3;
	cloned.descr = descr;
	cloned.text = text;
	return std::make_unique<BodyComment>(std::move(cloned));
}

size_t BodyComment::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	size_t szText = misc::serialize_str_len(enc, text, misc::NullT::yes);
	return 1 + 3 + szDescr + szText;
}

void BodyComment::serialize(vector<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(descr, text);
	dest.push_back(static_cast<BYTE>(enc));
	misc::serialize_str(Encoding::iso88591, dest, lang3, misc::NullT::no);
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	misc::serialize_str(enc, dest, text, misc::NullT::yes);
}


expected<BodyPicture, wstring> BodyPicture::parse(span<const BYTE> src) {
	auto resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return unexpected{std::move(resEnc.error())};
	}

	BodyPicture obj{};
	obj.mime = misc::parse_str_iso88591(src);
	obj.picType = static_cast<PicType>(src[0]);
	src = src.subspan(1);
	obj.descr = misc::parse_str(resEnc.value(), src);
	obj.bin.assign(src.begin(), src.end());
	return obj;
}

BodyPicture BodyPicture::from_pic(span<const BYTE> binData, wd::StrView mimeType) {
	BodyPicture obj{};
	obj.mime = mimeType.sv();
	obj.picType = PicType::cover_front;
	obj.bin.assign(binData.begin(), binData.end());
	return obj;
}

unique_ptr<Body> BodyPicture::clone() const {
	BodyPicture cloned{};
	cloned.mime = mime;
	cloned.picType = picType;
	cloned.descr = descr;
	cloned.bin = bin;
	return std::make_unique<BodyPicture>(std::move(cloned));
}

wstring BodyPicture::as_simple_text() const {
	return str::fmt(L"%s %s %s",
		id3v2::misc::fmt_pictype(picType),
		mime,
		str::fmt_bytes(bin.size()));
}

size_t BodyPicture::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(descr);
	size_t szMime = misc::serialize_str_len(Encoding::iso88591, mime, misc::NullT::yes);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	return 1 + szMime + 1 + szDescr + bin.size();
}

void BodyPicture::serialize(vector<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(descr);
	dest.push_back(static_cast<BYTE>(enc));
	misc::serialize_str(Encoding::iso88591, dest, mime, misc::NullT::yes);
	dest.push_back(static_cast<BYTE>(picType));
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	dest.insert(dest.end(), bin.begin(), bin.end());
}


expected<BodyGeob, wstring> BodyGeob::parse(span<const BYTE> src) {
	auto resEnc = misc::parse_enc(src);
	if (!resEnc) [[unlikely]] {
		return unexpected{std::move(resEnc.error())};
	}

	BodyGeob obj{};
	obj.mime = misc::parse_str_iso88591(src);
	obj.fileName = misc::parse_str(resEnc.value(), src);
	obj.descr = misc::parse_str(resEnc.value(), src);
	obj.encObj.assign(src.begin(), src.end());
	return obj;
}

unique_ptr<Body> BodyGeob::clone() const {
	BodyGeob cloned{};
	cloned.mime = mime;
	cloned.fileName = fileName;
	cloned.descr = descr;
	cloned.encObj = encObj;
	return std::make_unique<BodyGeob>(std::move(cloned));
}

wstring BodyGeob::as_simple_text() const {
	wstring buf{};
	buf.reserve(mime.length() + fileName.length() + descr.length() + 20); // arbitrary

	if (!mime.empty())
		buf.append(mime + L" ");
	if (!fileName.empty())
		buf.append(fileName + L" ");
	if (!descr.empty())
		buf.append(descr + L" ");
	buf.append(str::fmt_bytes(encObj.size()));
	return buf;
}

size_t BodyGeob::serialize_len() const {
	Encoding enc = misc::serialize_str_enc(fileName, descr);
	size_t szMime = misc::serialize_str_len(Encoding::iso88591, mime, misc::NullT::yes);
	size_t szFileName = misc::serialize_str_len(enc, fileName, misc::NullT::yes);
	size_t szDescr = misc::serialize_str_len(enc, descr, misc::NullT::yes);
	return 1 + szMime + szFileName + szDescr + encObj.size();
}

void BodyGeob::serialize(vector<BYTE> &dest) const {
	Encoding enc = misc::serialize_str_enc(fileName, descr);
	dest.push_back(static_cast<BYTE>(enc));
	misc::serialize_str(Encoding::iso88591, dest, mime, misc::NullT::yes);
	misc::serialize_str(enc, dest, fileName, misc::NullT::yes);
	misc::serialize_str(enc, dest, descr, misc::NullT::yes);
	dest.insert(dest.end(), encObj.begin(), encObj.end());
}
