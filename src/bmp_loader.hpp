#pragma once
#include "lib/lib.hpp"

struct BmpLoader final {
	HBITMAP hBmp = nullptr;
	int cx = 0, cy = 0;

	~BmpLoader() { clear(); }
	void clear();
	lib::Res<void> load(lib::VecVw<BYTE> bin);
};
