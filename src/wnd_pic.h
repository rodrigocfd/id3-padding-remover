#pragma once
#include "windlg/lib.h"
#include "bmp_loader.h"

class WndPic final : public wd::ui::BaseControl {
public:
	constexpr WndPic(const BmpLoader &bmpLoader, wd::ui::Menu &mnuPic)
		: _bmpLoader{bmpLoader}, _mnuPic{mnuPic} { }

	void redraw() const { InvalidateRect(hwnd(), nullptr, TRUE); }

private:
	void on_paint() override;
	void on_context_menu(POINT pt) override;

	const BmpLoader &_bmpLoader; // belongs to DlgEdit
	wd::ui::Menu &_mnuPic; // our context menu; belongs to DlgEdit
};
