#include "frame.hpp"
using namespace id3v2;
using lib::Arr;
using lib::Res;
using lib::Str;
using lib::StrVw;
using lib::Vec;
using lib::VecVw;

Res<Frame> Frame::new_parse(VecVw<BYTE> src) {
	Frame obj{};

	// Parse the 10-byte frame header.
	VecVw<BYTE> srcName4 = src.sub(0, 4);
	obj._name4 = misc::parse_str_iso88591(srcName4);

	Res<DWORD> resDeclaredSize = misc::parse_dword_be(src.sub(4));
	if (!resDeclaredSize) [[unlikely]] {
		return resDeclaredSize.map_err<Frame>();
	}
	obj._declaredSize = resDeclaredSize.ok_move() + 10; // also count 10-byte tag header
	if (obj._declaredSize > src.size()) [[unlikely]] {
		obj._declaredSize = src.size(); // if serialized with error, be complacent
	}

	obj._flags[0] = src[8];
	obj._flags[1] = src[9];

	src = src.sub(10, obj._declaredSize - 10); // skip frame header, truncate to declared frame size

	if (obj._name4 == L"COMM") {
		Res<BodyComment> comm = BodyComment::parse(src);
		if (!comm) [[unlikely]] {
			return comm.map_err<Frame>();
		}
		obj._body = lib::make_ptr<BodyComment>(comm.ok_move());
	} else if (obj._name4 == L"APIC") {
		Res<BodyPicture> apic = BodyPicture::parse(src);
		if (!apic) [[unlikely]] {
			return apic.map_err<Frame>();
		}
		obj._body = lib::make_ptr<BodyPicture>(apic.ok_move());
	} else if (obj._name4 == L"GEOB") {
		Res<BodyGeob> geob = BodyGeob::parse(src);
		if (!geob) [[unlikely]] {
			return geob.map_err<Frame>();
		}
		obj._body = lib::make_ptr<BodyGeob>(geob.ok_move());
	} else if (obj._name4 == L"TXXX") {
		Res<BodyUserText> ut = BodyUserText::parse(src);
		if (!ut) [[unlikely]] {
			return ut.map_err<Frame>();
		}
		obj._body = lib::make_ptr<BodyUserText>(ut.ok_move());
	} else if (obj._name4[0] == L'T' && obj._name4 != L"TDAT") {
		Res<BodyText> txt = BodyText::parse(src);
		if (!txt) [[unlikely]] {
			return txt.map_err<Frame>();
		}
		obj._body = lib::make_ptr<BodyText>(txt.ok_move());
	} else { // everything else is treated as raw binary
		obj._body = lib::make_ptr<BodyBinary>(BodyBinary::parse(src));
	}

	return lib::make_ok<Frame>(lib::move(obj));
}

Res<Frame> Frame::new_simple_text(StrVw name4, StrVw simpleText) {
	Frame obj{};
	obj._name4 = name4;
	if (obj._name4 == L"COMM") {
		obj._body = lib::make_ptr<BodyComment>(BodyComment::from_simple_text(simpleText));
	} else if (obj._name4[0] == L'T' && obj._name4 != L"TDAT") {
		obj._body = lib::make_ptr<BodyText>(BodyText::from_simple_text(simpleText));
	} else [[unlikely]] {
		return lib::make_err<Frame>(L"Invalid body type for creating a simple text frame: " + name4 + L".");
	}
	return lib::make_ok<Frame>(lib::move(obj));
}

Frame Frame::new_pic(VecVw<BYTE> picData, StrVw mimeType) {
	Frame obj{};
	obj._name4 = L"APIC";
	obj._body = lib::make_ptr<BodyPicture>(BodyPicture::from_pic(picData, mimeType));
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

void Frame::serialize(Vec<BYTE> &dest) const {
	misc::serialize_str(Encoding::iso88591, dest, _name4, misc::NullT::no);
	misc::serialize_dword_be(dest, static_cast<DWORD>(_body->serialize_len())); // don't count 10-byte header size
	dest.append(_flags[0], _flags[1]);
	_body->serialize(dest);
}

Res<void> Frame::set_simple_text(StrVw simpleText) {
	if (auto t = dynamic_cast<BodyText*>(_body.ptr()); t) {
		t->text = simpleText;
	} else if (auto u = dynamic_cast<BodyUserText*>(_body.ptr()); u) {
		u->descr.clear();
		u->text = simpleText;
	} else if (auto c = dynamic_cast<BodyComment*>(_body.ptr()); c) {
		c->lang3 = L"eng";
		c->descr.clear();
		c->text = simpleText;
	} else {
		return lib::make_err<void>(L"Invalid body type for writing simple text: " + _name4 + L".");
	}
	return lib::make_ok<void>();
}
