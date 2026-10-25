#pragma once
#include "lib/lib.hpp"
#include "bmp_loader.hpp"

class WndPic final : public lib::ui::BaseControl {
public:
	constexpr WndPic(const BmpLoader &bmpLoader, lib::ui::Menu &mnuPic)
		: _bmpLoader{bmpLoader}, _mnuPic{mnuPic} { }

	void redraw() const { InvalidateRect(hwnd(), nullptr, TRUE); }

private:
	void on_paint() override;
	void on_context_menu(POINT pt) override;

	const BmpLoader &_bmpLoader; // belongs to DlgEdit
	lib::ui::Menu &_mnuPic; // our context menu; belongs to DlgEdit
};
