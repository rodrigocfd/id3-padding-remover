#include "wnd_pic.hpp"

void WndPic::on_paint() {
	PAINTSTRUCT ps{};
	const HDC hdc = BeginPaint(hwnd(), &ps);

	if (_bmpLoader.hBmp) {
		const HDC hdcMem = CreateCompatibleDC(hdc);
		const HGDIOBJ hBmpOld = SelectObject(hdcMem, _bmpLoader.hBmp);
		SetStretchBltMode(hdc, HALFTONE);
		SetBrushOrgEx(hdc, 0, 0, nullptr);
		StretchBlt(hdc, 0, 0, ps.rcPaint.right, ps.rcPaint.bottom, hdcMem,
			0, 0, _bmpLoader.cx, _bmpLoader.cy, SRCCOPY);
		SelectObject(hdcMem, hBmpOld);
		DeleteDC(hdcMem);
	}

	EndPaint(hwnd(), &ps);
}

void WndPic::on_context_menu(POINT pt) {
	ScreenToClient(hwnd(), &pt);
	_mnuPic.show_at_point(pt, GetParent(hwnd()), hwnd());
}
