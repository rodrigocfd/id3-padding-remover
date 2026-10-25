#include "bmp_loader.hpp"
#include <wincodec.h>
using lib::ComPtr;
using lib::Res;
using lib::VecVw;

#ifdef _MSC_VER
#pragma comment(lib, "windowscodecs.lib")
#endif

void BmpLoader::clear() {
	if (hBmp) {
		DeleteObject(hBmp);
		hBmp = nullptr;
	}
}

Res<void> BmpLoader::load(VecVw<BYTE> bin) {
	ComPtr<IWICImagingFactory> factory{};
	factory.co_create_instance(CLSID_WICImagingFactory, CLSCTX_INPROC_SERVER);

	ComPtr<IWICStream> stream{};
	factory->CreateStream(stream.pptr());
	HRESULT hr = stream->InitializeFromMemory(const_cast<BYTE*>(bin.ptr()), static_cast<DWORD>(bin.size()));
	if (FAILED(hr)) [[unlikely]] {
		return lib::make_err<void>(L"IWICStream::InitializeFromMemory failed.\n" + lib::str::fmt_err(hr));
	}

	ComPtr<IWICBitmapDecoder> decoder{};
	hr = factory->CreateDecoderFromStream(stream.ptr(), nullptr, WICDecodeMetadataCacheOnLoad, decoder.pptr());
	if (FAILED(hr)) [[unlikely]] {
		return lib::make_err<void>(L"IWICImagingFactory::CreateDecoderFromStream failed.\n" + lib::str::fmt_err(hr));
	}

	ComPtr<IWICBitmapFrameDecode> frameDec{};
	hr = decoder->GetFrame(0, frameDec.pptr());
	if (FAILED(hr)) [[unlikely]] {
		return lib::make_err<void>(L"IWICBitmapDecoder::GetFrame failed.\n" + lib::str::fmt_err(hr));
	}

	ComPtr<IWICFormatConverter> fmtConv{};
	factory->CreateFormatConverter(fmtConv.pptr());
	fmtConv->Initialize(frameDec.ptr(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone,
		nullptr, 0, WICBitmapPaletteTypeCustom);

	UINT width = 0, height = 0;
	hr = fmtConv->GetSize(&width, &height);
	if (FAILED(hr)) [[unlikely]] {
		return lib::make_err<void>(L"IWICFormatConverter::GetSize failed.\n" + lib::str::fmt_err(hr));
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
		return lib::make_err<void>(L"CreateDIBSection failed.\n" + lib::str::fmt_err(GetLastError()));
	}

	const UINT stride = cx * 4;
	hr = fmtConv->CopyPixels(nullptr, stride, stride * cy, pRgbBits);
	if (FAILED(hr)) [[unlikely]] {
		return lib::make_err<void>(L"IWICFormatConverter::CopyPixels failed.\n" + lib::str::fmt_err(hr));
	}

	return lib::make_ok<void>();
}
