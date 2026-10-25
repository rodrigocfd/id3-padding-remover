#pragma once
#include "lib/lib.hpp"
#include "ids.hpp"

class DlgMain final : public lib::ui::BaseDialog {
public:
	DlgMain() : BaseDialog{id::DLG_MAIN, id::ICO_FOULBACHELOR} { }

private:
	bool on_init_dialog() override;
	void on_destroy() override;
	void on_size(WORD req, SIZE sz) override;
	void on_init_menu_popup(HMENU hMenu) override;
	bool on_drag_enter(const lib::Vec<lib::Str> &files) override;
	void on_drag_drop(const lib::Vec<lib::Str> &files) override;
	bool on_command(WORD cmdId, WORD code) override;
	bool on_notify(NMHDR &nm) override;

	void list_delete_item(const NMHDR &nm) const;
	void list_header_lick(const NMHDR &nm);
	void menu_file_open() const;
	void menu_file_edit();
	void menu_file_resave();
	void menu_del_pic(bool delRg);

	void update_titlebar_num_files(size_t numFiles) const;
	void sort_list() const;
	void add_mp3s_to_list(const lib::Vec<lib::Str> &files) const;
	void add_one_mp3_to_list(lib::StrVw filePath) const;
	void render_mp3_in_list(lib::ui::ListView::Item item) const;

	lib::ui::ListView     _lstFiles{this, id::LST_FILES};
	lib::ui::Layout       _layout{this, 1};
	lib::ui::DropTarget   _lstFilesDropTarget{};
	lib::ui::MenuResource _mnuFiles{};
	lib::ui::ImageList    _imgList{};

	int _curSortCol = 0;
	lib::ui::ListView::Sort _curSortDir = lib::ui::ListView::Sort::asc_i;
};
