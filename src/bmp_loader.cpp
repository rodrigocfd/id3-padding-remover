#include "bmp_loader.h"
#include <wincodec.h>
using std::expected;
using std::span;
using std::unexpected;
using std::wstring;
namespace str = wd::str;

#ifdef _MSC_VER
#pragma comment(lib, "windowscodecs.lib")
#endif

void BmpLoader::clear() {
	if (hBmp) {
		DeleteObject(hBmp);
		hBmp = nullptr;
	}
}

expected<void, wstring> BmpLoader::load(span<const BYTE> bin) {
	wd::ComPtr<IWICImagingFactory> factory{};
	if (auto res = factory.co_create_instance(CLSID_WICImagingFactory, CLSCTX_INPROC_SERVER); !res) [[unlikely]] {
		return unexpected{L"CoCreateInstance failed for IWICImagingFactory.\n" + str::fmt_err(res.error(), true)};
	}

	wd::ComPtr<IWICStream> stream{};
	factory->CreateStream(stream.pptr());
	HRESULT hr = stream->InitializeFromMemory(const_cast<BYTE*>(bin.data()), static_cast<DWORD>(bin.size()));
	if (FAILED(hr)) [[unlikely]] {
		return unexpected{L"IWICStream::InitializeFromMemory failed.\n" + str::fmt_err(hr, true)};
	}

	wd::ComPtr<IWICBitmapDecoder> decoder{};
	hr = factory->CreateDecoderFromStream(stream.ptr(), nullptr, WICDecodeMetadataCacheOnLoad, decoder.pptr());
	if (FAILED(hr)) [[unlikely]] {
		return unexpected{L"IWICImagingFactory::CreateDecoderFromStream failed.\n" + str::fmt_err(hr, true)};
	}

	wd::ComPtr<IWICBitmapFrameDecode> frameDec{};
	hr = decoder->GetFrame(0, frameDec.pptr());
	if (FAILED(hr)) [[unlikely]] {
		return unexpected{L"IWICBitmapDecoder::GetFrame failed.\n" + str::fmt_err(hr, true)};
	}

	wd::ComPtr<IWICFormatConverter> fmtConv{};
	factory->CreateFormatConverter(fmtConv.pptr());
	fmtConv->Initialize(frameDec.ptr(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone,
		nullptr, 0, WICBitmapPaletteTypeCustom);

	UINT width = 0, height = 0;
	hr = fmtConv->GetSize(&width, &height);
	if (FAILED(hr)) [[unlikely]] {
		return unexpected{L"IWICFormatConverter::GetSize failed.\n" + str::fmt_err(hr, true)};
	}
	cx = width; // store
	cy = height;

	const BITMAPINFO bmi{
		.bmiHeader{
			.biSize = sizeof(BITMAPINFOHEADER),
			.biWidth = cx,
			.biHeight = -cy, // top-down
			.biPlanes = 1,
			.biBitCount = 32,
			.biCompression = BI_RGB,
		},
	};

	clear();
	BYTE *pRgbBits = nullptr;
	hBmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, reinterpret_cast<void**>(&pRgbBits), nullptr, 0);
	if (!hBmp) [[unlikely]] {
		return unexpected{L"CreateDIBSection failed.\n" + str::fmt_err(GetLastError(), true)};
	}

	const UINT stride = cx * 4;
	hr = fmtConv->CopyPixels(nullptr, stride, stride * cy, pRgbBits);
	if (FAILED(hr)) [[unlikely]] {
		return unexpected{L"IWICFormatConverter::CopyPixels failed.\n" + str::fmt_err(hr, true)};
	}

	return {};
}
