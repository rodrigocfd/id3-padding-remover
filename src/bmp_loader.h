#pragma once
#include "windlg/lib.h"

struct BmpLoader final {
	HBITMAP hBmp = nullptr;
	int cx = 0, cy = 0;

	~BmpLoader() { clear(); }
	void clear();
	std::expected<void, std::wstring> load(std::span<const BYTE> bin);
};
