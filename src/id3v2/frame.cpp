#include "frame.h"
using std::expected;
using std::span;
using std::unexpected;
using std::vector;
using std::wstring;
using namespace id3v2;
namespace str = wd::str;

expected<Frame, wstring> Frame::parse(span<const BYTE> src) {
	Frame obj{};

	// Parse the 10-byte frame header.
	span<const BYTE> srcName4 = src.first(4);
	obj._name4 = misc::parse_str_iso88591(srcName4);

	auto resDeclaredSize = misc::parse_dword_be(src.subspan(4));
	if (!resDeclaredSize) [[unlikely]] {
		return unexpected{std::move(resDeclaredSize.error())};
	}
	obj._declaredSize = resDeclaredSize.value() + 10; // also count 10-byte tag header
	if (obj._declaredSize > src.size()) [[unlikely]] {
		obj._declaredSize = src.size(); // if serialized with error, be complacent
	}

	obj._flags[0] = src[8];
	obj._flags[1] = src[9];

	src = src.subspan(10, obj._declaredSize - 10); // skip frame header, truncate to declared frame size

	if (obj._name4 == L"COMM") {
		auto resComm = BodyComment::parse(src);
		if (!resComm) [[unlikely]] {
			return unexpected{std::move(resComm.error())};
		}
		obj._body = std::make_unique<BodyComment>(std::move(resComm.value()));
	} else if (obj._name4 == L"APIC") {
		auto resApic = BodyPicture::parse(src);
		if (!resApic) [[unlikely]] {
			return unexpected{std::move(resApic.error())};
		}
		obj._body = std::make_unique<BodyPicture>(std::move(resApic.value()));
	} else if (obj._name4 == L"GEOB") {
		auto resGeob = BodyGeob::parse(src);
		if (!resGeob) [[unlikely]] {
			return unexpected{std::move(resGeob.error())};
		}
		obj._body = std::make_unique<BodyGeob>(std::move(resGeob.value()));
	} else if (obj._name4 == L"TXXX") {
		auto resUt = BodyUserText::parse(src);
		if (!resUt) [[unlikely]] {
			return unexpected{std::move(resUt.error())};
		}
		obj._body = std::make_unique<BodyUserText>(std::move(resUt.value()));
	} else if (obj._name4[0] == L'T' && obj._name4 != L"TDAT") {
		auto resTxt = BodyText::parse(src);
		if (!resTxt) [[unlikely]] {
			return unexpected{std::move(resTxt.error())};
		}
		obj._body = std::make_unique<BodyText>(std::move(resTxt.value()));
	} else { // everything else is treated as raw binary
		obj._body = std::make_unique<BodyBinary>(BodyBinary::parse(src));
	}

	return obj;
}

expected<Frame, wstring> Frame::new_simple_text(wd::StrView name4, wd::StrView simpleText) {
	Frame obj{};
	obj._name4 = name4.sv();
	if (obj._name4 == L"COMM") {
		obj._body = std::make_unique<BodyComment>(BodyComment::from_simple_text(simpleText));
	} else if (obj._name4[0] == L'T' && obj._name4 != L"TDAT") {
		obj._body = std::make_unique<BodyText>(BodyText::from_simple_text(simpleText));
	} else [[unlikely]] {
		return unexpected{str::fmt(L"Invalid body type for creating a simple text frame: %s.", name4)};
	}
	return obj;
}

Frame Frame::new_pic(span<const BYTE> picData, wd::StrView mimeType) {
	Frame obj{};
	obj._name4 = L"APIC";
	obj._body = std::make_unique<BodyPicture>(BodyPicture::from_pic(picData, mimeType));
	return obj;
}

Frame Frame::clone() const {
	Frame cloned{};
	cloned._name4 = _name4;
	cloned._declaredSize = _declaredSize;
	cloned._flags = _flags;
	cloned._body = _body->clone();
	return cloned;
}

size_t Frame::serialize_len() const {
	return 10 + _body->serialize_len(); // start with 10-byte frame header
}

void Frame::serialize(vector<BYTE> &dest) const {
	misc::serialize_str(Encoding::iso88591, dest, _name4, misc::NullT::no);
	misc::serialize_dword_be(dest, static_cast<DWORD>(_body->serialize_len())); // don't count 10-byte header size
	dest.insert(dest.end(), _flags.begin(), _flags.end());
	_body->serialize(dest);
}

expected<void, wstring> Frame::set_simple_text(wd::StrView simpleText) {
	if (auto t = dynamic_cast<BodyText*>(_body.get())) {
		t->text = simpleText.sv();
	} else if (auto u = dynamic_cast<BodyUserText*>(_body.get())) {
		u->descr.clear();
		u->text = simpleText.sv();
	} else if (auto c = dynamic_cast<BodyComment*>(_body.get())) {
		c->lang3 = L"eng";
		c->descr.clear();
		c->text = simpleText.sv();
	} else {
		return unexpected{str::fmt(L"Invalid body type for writing simple text: %s.", _name4)};
	}
	return {};
}
