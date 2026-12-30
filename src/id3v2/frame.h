#pragma once
#include <array>
#include "body.h"

namespace id3v2 {

	class Frame final {
	public:
		Frame(const Frame&) = delete;
		Frame& operator=(const Frame&) = delete; // non-copyable
		Frame(Frame&&) = default;
		Frame& operator=(Frame&&) = default; // movable

		[[nodiscard]] static std::expected<Frame, std::wstring> parse(std::span<const BYTE> src);
		[[nodiscard]] static std::expected<Frame, std::wstring> new_simple_text(wd::StrView name4, wd::StrView simpleText);
		[[nodiscard]] static Frame new_pic(std::span<const BYTE> picData, wd::StrView mimeType);

		[[nodiscard]] constexpr wd::StrView name4() const    { return _name4; }
		[[nodiscard]] constexpr size_t declared_size() const { return _declaredSize; }
		[[nodiscard]] constexpr const Body* body() const     { return _body.get(); }
		[[nodiscard]] constexpr Body* body()                 { return _body.get(); }
		[[nodiscard]] Frame clone() const;
		[[nodiscard]] size_t serialize_len() const;
		void serialize(std::vector<BYTE> &dest) const;
		[[nodiscard]] std::wstring as_simple_text() const    { return _body->as_simple_text(); }
		std::expected<void, std::wstring> set_simple_text(wd::StrView simpleText);

	private:
		Frame() = default;
		std::wstring _name4{};
		size_t _declaredSize = 0; // used only at parsing
		std::array<BYTE, 2> _flags{};
		std::unique_ptr<Body> _body{}; // polymorphic
	};

}
