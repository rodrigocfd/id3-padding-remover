#pragma once
#include <memory>
#include "misc.h"

namespace id3v2 {

	struct Body {
		virtual ~Body() = default;
		Body() = default;

		[[nodiscard]] virtual std::unique_ptr<Body> clone() const = 0; // Can't be copyable because we're stored in unique_ptr.
		[[nodiscard]] virtual std::wstring as_simple_text() const = 0;
		[[nodiscard]] virtual size_t serialize_len() const = 0;
		virtual void serialize(std::vector<BYTE> &dest) const = 0;
	};

	struct BodyText final : public Body {
		[[nodiscard]] static std::expected<BodyText, std::wstring> parse(std::span<const BYTE> src);
		[[nodiscard]] static BodyText from_simple_text(wd::StrView simpleText);

		[[nodiscard]] std::unique_ptr<Body> clone() const override;
		[[nodiscard]] std::wstring as_simple_text() const override { return text; }
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(std::vector<BYTE> &dest) const override;

		std::wstring text{};
	private:
		BodyText() = default;
	};

	struct BodyUserText final : public Body {
		[[nodiscard]] static std::expected<BodyUserText, std::wstring> parse(std::span<const BYTE> src);

		[[nodiscard]] std::unique_ptr<Body> clone() const override;
		[[nodiscard]] std::wstring as_simple_text() const override { return wd::str::fmt(L"%s %s", descr, text); }
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(std::vector<BYTE> &dest) const override;

		std::wstring descr{}, text{};
	private:
		BodyUserText() = default;
	};

	struct BodyBinary final : public Body {
		[[nodiscard]] static BodyBinary parse(std::span<const BYTE> src);

		[[nodiscard]] std::unique_ptr<Body> clone() const override;
		[[nodiscard]] std::wstring as_simple_text() const override    { return wd::str::fmt_bytes(bin.size()); }
		[[nodiscard]] constexpr size_t serialize_len() const override { return bin.size(); }
		void serialize(std::vector<BYTE> &dest) const override;

		std::vector<BYTE> bin{};
	private:
		BodyBinary() = default;
	};

	struct BodyComment final : public Body {
	public:
		[[nodiscard]] static std::expected<BodyComment, std::wstring> parse(std::span<const BYTE> src);
		[[nodiscard]] static BodyComment from_simple_text(wd::StrView simpleText);

		[[nodiscard]] std::unique_ptr<Body> clone() const override;
		[[nodiscard]] std::wstring as_simple_text() const override { return text; }
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(std::vector<BYTE> &dest) const override;

		std::wstring lang3{}, descr{}, text{};
	private:
		BodyComment() = default;
	};

	struct BodyPicture final : public Body {
		[[nodiscard]] static std::expected<BodyPicture, std::wstring> parse(std::span<const BYTE> src);
		[[nodiscard]] static BodyPicture from_pic(std::span<const BYTE> binData, wd::StrView mimeType);

		[[nodiscard]] std::unique_ptr<Body> clone() const override;
		[[nodiscard]] std::wstring as_simple_text() const override;
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(std::vector<BYTE> &dest) const override;

		std::wstring mime{};
		PicType picType = PicType::other;
		std::wstring descr{};
		std::vector<BYTE> bin{};
	private:
		BodyPicture() = default;
	};

	struct BodyGeob final : public Body {
		[[nodiscard]] static std::expected<BodyGeob, std::wstring> parse(std::span<const BYTE> src);

		[[nodiscard]] std::unique_ptr<Body> clone() const override;
		[[nodiscard]] std::wstring as_simple_text() const override;
		[[nodiscard]] size_t serialize_len() const override;
		void serialize(std::vector<BYTE> &dest) const override;

		std::wstring mime{}, fileName{}, descr{};
		std::vector<BYTE> encObj{};
	private:
		BodyGeob() = default;
	};

}
