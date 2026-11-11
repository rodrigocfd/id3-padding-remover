#pragma once
#include "body.hpp"

namespace id3v2 {

	class Frame final {
	private:
		Frame() = default;
		Frame(const Frame&) = delete;
		Frame& operator=(const Frame&) = delete; // non-copyable
	public:
		Frame(Frame&&) = default;
		Frame& operator=(Frame&&) = default; // movable

		[[nodiscard]] static lib::Res<Frame> new_parse(lib::VecVw<BYTE> src); // Constructor.
		[[nodiscard]] static lib::Res<Frame> new_simple_text(lib::StrVw name4, lib::StrVw simpleText); // Constructor.
		[[nodiscard]] static Frame new_pic(lib::VecVw<BYTE> picData, lib::StrVw mimeType); // Constructor.

		[[nodiscard]] constexpr lib::StrVw name4() const     { return _name4; }
		[[nodiscard]] constexpr size_t declared_size() const { return _declaredSize; }
		[[nodiscard]] constexpr const Body* body() const     { return _body.ptr(); }
		[[nodiscard]] constexpr Body* body()                 { return _body.ptr(); }
		[[nodiscard]] Frame clone() const;
		[[nodiscard]] size_t serialize_len() const;
		void serialize(lib::Vec<BYTE> &dest) const;
		[[nodiscard]] lib::Str as_simple_text() const        { return _body->as_simple_text(); }
		lib::Res<void> set_simple_text(lib::StrVw simpleText);

	private:
		lib::Str _name4{};
		size_t _declaredSize = 0; // used only at parsing
		lib::Arr<BYTE, 2> _flags{};
		lib::Ptr<Body> _body{}; // polymorphic
	};

}
