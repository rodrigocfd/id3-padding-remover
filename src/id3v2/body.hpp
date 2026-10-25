#pragma once
#include "misc.hpp"

namespace id3v2 {

	struct Body {
		virtual ~Body() = default;
		Body() = default;

		Body(const Body&) = delete;
		Body& operator=(const Body&) = delete; // non-copyable
		Body(Body&&) = default;
		Body& operator=(Body&&) = default; // movable

		[[nodiscard]] virtual lib::Ptr<Body> clone() const = 0;
		[[nodiscard]] virtual lib::Str as_simple_text() const = 0;
		[[nodiscard]] virtual size_t serialize_len() const = 0;
		virtual void serialize(lib::Vec<BYTE> &dest) const = 0;
	};

	struct BodyText final : public Body {
	private:
		BodyText() = default;
	public:
		static [[nodiscard]] lib::Res<BodyText> parse(lib::VecVw<BYTE> src); // Constructor.
		static [[nodiscard]] BodyText from_simple_text(lib::StrVw simpleText); // Constructor.

		[[nodiscard]] lib::Ptr<Body> clone() const override;
		[[nodiscard]] lib::Str as_simple_text() const override { return text; }
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(lib::Vec<BYTE> &dest) const override;

		lib::Str text{};
	};

	struct BodyUserText final : public Body {
	private:
		BodyUserText() = default;
	public:
		static [[nodiscard]] lib::Res<BodyUserText> parse(lib::VecVw<BYTE> src); // Constructor.

		[[nodiscard]] lib::Ptr<Body> clone() const override;
		[[nodiscard]] lib::Str as_simple_text() const override { return descr + L" " + text; }
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(lib::Vec<BYTE> &dest) const override;

		lib::Str descr{}, text{};
	};

	struct BodyBinary final : public Body {
	private:
		BodyBinary() = default;
	public:
		static [[nodiscard]] BodyBinary parse(lib::VecVw<BYTE> src); // Constructor.

		lib::Ptr<Body> clone() const override;
		[[nodiscard]] lib::Str as_simple_text() const override        { return lib::str::fmt_bytes(bin.size()); }
		[[nodiscard]] constexpr size_t serialize_len() const override { return bin.size(); }
		void serialize(lib::Vec<BYTE> &dest) const override;

		lib::Vec<BYTE> bin{};
	};

	struct BodyComment final : public Body {
	private:
		BodyComment() = default;
	public:
		static [[nodiscard]] lib::Res<BodyComment> parse(lib::VecVw<BYTE> src); // Constructor.
		static [[nodiscard]] BodyComment from_simple_text(lib::StrVw simpleText); // Constructor.

		lib::Ptr<Body> clone() const override;
		[[nodiscard]] lib::Str as_simple_text() const override { return text; }
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(lib::Vec<BYTE> &dest) const override;

		lib::Str lang3{}, descr{}, text{};
	};

	struct BodyPicture final : public Body {
	private:
		BodyPicture() = default;
	public:
		static [[nodiscard]] lib::Res<BodyPicture> parse(lib::VecVw<BYTE> src); // Constructor.
		static [[nodiscard]] BodyPicture from_pic(lib::VecVw<BYTE> binData, lib::StrVw mimeType); // Constructor.

		lib::Ptr<Body> clone() const override;
		[[nodiscard]] lib::Str as_simple_text() const override;
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(lib::Vec<BYTE> &dest) const override;

		lib::Str mime{};
		PicType picType = PicType::other;
		lib::Str descr{};
		lib::Vec<BYTE> bin{};
	};

	struct BodyGeob final : public Body {
	private:
		BodyGeob() = default;
	public:
		static [[nodiscard]] lib::Res<BodyGeob> parse(lib::VecVw<BYTE> src); // Constructor.

		lib::Ptr<Body> clone() const override;
		[[nodiscard]] lib::Str as_simple_text() const override;
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(lib::Vec<BYTE> &dest) const override;

		lib::Str mime{}, fileName{}, descr{};
		lib::Vec<BYTE> encObj{};
	};

}
