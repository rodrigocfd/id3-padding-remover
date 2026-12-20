#include <crtdbg.h>
#include "wnd_main.h"
using std::vector;
using std::wstring;
namespace path = wd::path;
namespace str = wd::str;
namespace ui = wd::ui;

int APIENTRY wWinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE, _In_ LPWSTR, _In_ int cmdShow) {
	int ret = 0;
	{
		wd::OleInit ole = wd::OleInit{};
		WndMain dlg{};
		ret = ui::run_main_dialog(hInst, cmdShow, dlg, {
			{ui::Acc::Key::ctrl, 'O', id::MNU_FILE_OPEN},
			{ui::Acc::Key::none, VK_F1, id::MNU_FILE_ABOUT},
		});
	}
	if (_CrtDumpMemoryLeaks())
		MessageBoxW(nullptr, L"A memory leak was found.", L"Memory leak", MB_ICONERROR);
	return ret;
}

bool WndMain::on_init_dialog() {
	_imgList.create16()
		.add_file_ext(L"mp3");

	_mnuFiles.create_popup()
		.add(L"&Open files...\tCtrl+O", id::MNU_FILE_OPEN)
		.add(L"&Edit...", id::MNU_FILE_EDIT)
		.add(L"&Remove\tDel", id::MNU_FILE_REMOVE)
		.add_sep()
		.add(L"Re-&save", id::MNU_FILE_RESAVE)
		.add(L"Delete &pic", id::MNU_FILE_DELPIC)
		.add(L"Delete pic and R&G", id::MNU_FILE_DELPICRG)
		.add_sep()
		.add(L"&About...\tF1", id::MNU_FILE_ABOUT);

	_lstFiles.activate_mods(_mnuFiles)
		.set_full_row_sel()
		.set_image_list16(_imgList)
		.col_add(L"File", 1)
		.col_add(L"Pad", ui::dpi_x(50), ui::ListView::Align::right)
		.col_add(L"Pic", ui::dpi_x(30), ui::ListView::Align::center)
		.col_add(L"RG", ui::dpi_x(30), ui::ListView::Align::center)
		.col_add(L"Artist", ui::dpi_x(90))
		.col_add(L"Year", ui::dpi_x(40), ui::ListView::Align::center)
		.col_add(L"Album", ui::dpi_x(100))
		.col_add(L"T#", ui::dpi_x(30), ui::ListView::Align::right)
		.col_add(L"Title", ui::dpi_x(100))
		.col_add(L"Genre", ui::dpi_x(90))
		.col_add(L"Performer", ui::dpi_x(70))
		.col_add(L"Composer", ui::dpi_x(70))
		.col_add(L"Lyricist", ui::dpi_x(70))
		.col_add(L"Orig. artist", ui::dpi_x(70))
		.col_add(L"Comment", ui::dpi_x(70))
		.col(0).set_width_to_fill();

	_layout.add(ui::Lay::resz_resz, id::LST_FILES);
	(void)_lstFilesDropTarget.register_drag_drop(_lstFiles);
	sort_list();
	return true;
}

void WndMain::on_destroy() {
	(void)_lstFilesDropTarget.revoke_drag_drop();
	PostQuitMessage(0);
}

void WndMain::on_size(WORD req, SIZE sz) {
	if (req != SIZE_MINIMIZED) [[likely]] {
		_layout.rearrange(req, sz);
		_lstFiles.col(0).set_width_to_fill();
	}
}

void WndMain::on_init_menu_popup(HMENU hMenu) {
	if (hMenu == _mnuFiles.hmenu()) [[likely]] {
		_mnuFiles.set_default_cmd(id::MNU_FILE_EDIT);
		_mnuFiles.enable_cmd(_lstFiles.item_selected_count() > 0,
			{id::MNU_FILE_EDIT, id::MNU_FILE_RESAVE, id::MNU_FILE_REMOVE, id::MNU_FILE_DELPIC, id::MNU_FILE_DELPICRG});
	}
}

bool WndMain::on_drag_enter(const vector<wstring> &files) {
	for (auto &&file : files) {
		if (path::is_dir(file)) {
			for (auto &&subFile : wd::DirIter{file}) { // go only 1 level deep
				if (str::ends_with_i(subFile.path, L".mp3"))
					return true; // at least 1 MP3 file, proceed to drop
			}
		} else {
			if (str::ends_with_i(file, L".mp3"))
				return true; // at least 1 MP3 file, proceed to drop
		}
	}
	return false; // no MP3 found amongst all files, don't proceed to drop
}

void WndMain::on_drag_drop(const vector<wstring> &files) {
	add_mp3s_to_list(files);
}

bool WndMain::on_command(WORD cmdId, WORD) {
	switch (cmdId) {
		case id::MNU_FILE_OPEN:     menu_file_open(); return true;
		case id::MNU_FILE_EDIT:     menu_file_edit(); return true;
		case id::MNU_FILE_REMOVE:   _lstFiles.item_remove_selected(); return true;
		case id::MNU_FILE_RESAVE:   menu_file_resave(); return true;
		case id::MNU_FILE_DELPIC:   menu_del_pic(false); return true;
		case id::MNU_FILE_DELPICRG: menu_del_pic(true); return true;
		case id::MNU_FILE_ABOUT:    ui::msg_about(this, id::ICO_FOULBACHELOR); return true;
	}
	return false;
}

bool WndMain::on_notify(NMHDR &nm) {
	switch (nm.idFrom) {
		case id::LST_FILES:
			switch (nm.code) {
				case NM_DBLCLK:       menu_file_edit(); return true;
				case LVN_ITEMCHANGED: update_titlebar_num_files(_lstFiles.item_count()); return true;
				case LVN_DELETEITEM:  list_delete_item(nm); return true;
				case LVN_KEYDOWN:
					switch (reinterpret_cast<const NMLVKEYDOWN&>(nm).wVKey) {
						case VK_RETURN: menu_file_edit(); return true;
						case VK_DELETE: _lstFiles.item_remove_selected(); return true;
					}
					break;
				case HDN_ITEMCLICK: list_header_lick(nm); return true;
			}
			break;
	}
	return false;
}
