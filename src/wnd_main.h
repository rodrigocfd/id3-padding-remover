#pragma once
#include "windlg/lib.h"
#include "id3v2/tag.h"
#include "ids.h"

class WndMain final : public wd::ui::BaseDialog {
public:
	WndMain() : BaseDialog{id::DLG_MAIN, id::ICO_FOULBACHELOR} { }

private:
	bool on_init_dialog() override;
	void on_destroy() override;
	void on_size(WORD req, SIZE sz) override;
	void on_init_menu_popup(HMENU hMenu) override;
	bool on_drag_enter(const std::vector<std::wstring> &files) override;
	void on_drag_drop(std::vector<std::wstring> &files) override;
	bool on_command(WORD cmdId, WORD code) override;
	bool on_notify(NMHDR &nm) override;

	void list_delete_item(const NMHDR &nm) const;
	void list_header_lick(const NMHDR &nm);
	void menu_file_open();
	void menu_file_edit();
	void menu_file_resave();
	void menu_del_pic(bool delRg);

	void update_titlebar_num_files(size_t numFiles);
	void sort_list();
	void add_mp3s_to_list(std::vector<std::wstring> files);
	void save_sel_tags_async(std::vector<id3v2::Tag> tags, std::vector<std::wstring> mp3Paths);
	void render_mp3_in_list(wd::ui::ListView::Item item);

	wd::ui::ListView     _lstFiles{this, id::LST_FILES};
	wd::ui::Layout       _layout{this, 1};
	wd::ui::DropTarget   _lstFilesDropTarget{};
	wd::ui::MenuResource _mnuFiles{};
	wd::ui::ImageList    _imgList{};

	int _curSortCol = 0;
	wd::ui::ListView::Sort _curSortDir = wd::ui::ListView::Sort::asc_i;
};
