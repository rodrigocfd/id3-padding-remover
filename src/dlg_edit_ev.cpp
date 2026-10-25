#include "dlg_edit.hpp"
namespace ui = lib::ui;

bool DlgEdit::on_init_dialog() {
	_mnuFrames.create_popup()
		.add(L"Move &up", id::MNU_FRAME_MOVEUP)
		.add(L"Move &down", id::MNU_FRAME_MOVEDOWN)
		.add_sep()
		.add(L"&Delete", id::MNU_FRAME_DELETE);
	_mnuPic.create_popup()
		.add(L"Insert &new...", id::MNU_PIC_INSERTNEW)
		.add_sep()
		.add(L"E&xport...", id::MNU_PIC_EXPORT)
		.add(L"&Delete", id::MNU_PIC_DELETE);

	_lstFrames.activate_mods(_mnuFrames)
		.set_full_row_sel()
		.set_grid_lines()
		.col_add(L"Frame", ui::dpi_x(56))
		.col_add(L"Value", 1)
		.col(1).set_width_to_fill();

	_cmbGenre.item_add(consts::GENRES);
	fill_textboxes_and_pic();
	fill_frames_list();

	ui::create_custom_control(this, _wndPic, {
		.border = true,
		.bgColor = COLOR_WINDOW,
		.position = ui::dpi_pt(410, 40),
		.size = ui::dpi_sz(220, 220),
	});

	ui::Edit{this, id::TXT_ARTIST}.focus(); // first field
	return true;
}

void DlgEdit::on_init_menu_popup(HMENU hMenu) {
	if (hMenu == _mnuFrames.hmenu()) {
		bool oneTag = _tags.size() == 1;
		bool hasSel = _lstFrames.item_selected_count() > 0;
		bool firstIsSel = _lstFrames.item(0).is_selected();
		bool lastIsSel = _lstFrames.item(static_cast<int>(_lstFrames.item_count()) - 1).is_selected();

		_mnuFrames.enable_cmd(oneTag && hasSel && !firstIsSel, id::MNU_FRAME_MOVEUP);
		_mnuFrames.enable_cmd(oneTag && hasSel && !lastIsSel, id::MNU_FRAME_MOVEDOWN);
		_mnuFrames.enable_cmd(oneTag && hasSel, id::MNU_FRAME_DELETE);

	} else if (hMenu == _mnuPic.hmenu()) {
		bool hasUniqueApic = id3v2::same_frame_across_all_tags(L"APIC", _tags) != nullptr;
		_mnuPic.enable_cmd(hasUniqueApic, id::MNU_PIC_EXPORT);

		bool hasPic = false;
		for (auto &&tag : _tags) {
			if (tag.frame_by_name4(L"APIC")) {
				hasPic = true;
				break;
			}
		}
		_mnuPic.enable_cmd(hasPic, id::MNU_PIC_DELETE);
	}
}

bool DlgEdit::on_command(WORD cmdId, WORD code) {
	switch (cmdId) {
		case id::CHK_ARTIST:
		case id::CHK_TITLE:
		case id::CHK_SUBTITLE:
		case id::CHK_ALBUM:
		case id::CHK_TRACK:
		case id::CHK_YEAR:
		case id::CHK_GENRE:
		case id::CHK_PERFORMER:
		case id::CHK_PUBLISHER:
		case id::CHK_OARTIST:
		case id::CHK_OALBUM:
		case id::CHK_OYEAR:
		case id::CHK_COMPOSER:
		case id::CHK_LYRICIST:
		case id::CHK_COMMENT:
			switch (code) {
				case BN_CLICKED: chk_click(cmdId); return true;
			}
			break;
		case id::TXT_ARTIST:
		case id::TXT_TITLE:
		case id::TXT_SUBTITLE:
		case id::TXT_ALBUM:
		case id::TXT_TRACK:
		case id::TXT_YEAR:
		//case id::CMB_GENRE:
		case id::TXT_PERFORMER:
		case id::TXT_PUBLISHER:
		case id::TXT_OARTIST:
		case id::TXT_OALBUM:
		case id::TXT_OYEAR:
		case id::TXT_COMPOSER:
		case id::TXT_LYRICIST:
		case id::TXT_COMMENT:
			switch (code) {
				case EN_CHANGE: txt_change(cmdId, false); return true;
			}
			break;
		case id::CMB_GENRE:
			switch (code) {
				case CBN_SELCHANGE:  txt_change(cmdId, true); return true; // use chose genre from dropdown
				case CBN_EDITCHANGE: txt_change(cmdId, false); return true;
			}
			break;
		case id::MNU_FRAME_MOVEUP:   menu_frame_move(true); return true;
		case id::MNU_FRAME_MOVEDOWN: menu_frame_move(false); return true;
		case id::MNU_FRAME_DELETE:   menu_frame_delete(); return true;
		case id::MNU_PIC_INSERTNEW:  menu_pic_insert_new(); return true;
		case id::MNU_PIC_EXPORT:     menu_pic_export(); return true;
		case id::MNU_PIC_DELETE:     menu_pic_delete(); return true;

		case id::BTN_UNCHECK: btn_uncheck(); return true;
		case IDOK:            btn_ok(); return true;
		case IDCANCEL:        PostMessageW(hwnd(), WM_CLOSE, 0, 0); return true; // close on ESC
	}
	return false;
}

bool DlgEdit::on_notify(NMHDR &nm) {
	switch (nm.idFrom) {
		case id::LST_FRAMES:
			switch (nm.code) {
				case LVN_KEYDOWN:
					switch (reinterpret_cast<const NMLVKEYDOWN&>(nm).wVKey) {
						case VK_DELETE: menu_frame_delete(); return true;
					}
					break;
			}
			break;
	}
	return false;
}
