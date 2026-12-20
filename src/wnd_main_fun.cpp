#include "wnd_main.h"
#include "wnd_edit.h"
#include "id3v2/tag.h"
using std::unique_ptr;
using std::vector;
using std::wstring;
namespace path = wd::path;
namespace str = wd::str;
namespace ui = wd::ui;

void WndMain::list_delete_item(const NMHDR &nm) const {
	auto nmlv = reinterpret_cast<const NMLISTVIEW&>(nm);
	auto pTag = reinterpret_cast<id3v2::Tag*>(nmlv.lParam);
	auto dummy = unique_ptr<id3v2::Tag>{pTag}; // will be freed
}

void WndMain::list_header_lick(const NMHDR &nm) {
	auto nmh = reinterpret_cast<const NMHEADERW&>(nm);
	if (_curSortCol == nmh.iItem) { // same column
		_curSortDir = (_curSortDir == ui::ListView::Sort::asc_i) ?
			ui::ListView::Sort::desc_i : ui::ListView::Sort::asc_i; // invert sort direction
	} else {
		_curSortCol = nmh.iItem; // new col
		_curSortDir = ui::ListView::Sort::asc_i;
	}
	sort_list();
}

void WndMain::menu_file_open() {
	const vector<wstring> files = ui::file_open_multi(this,
		L"MP3 audio files|*.mp3|"
		L"All files      |*.*"
	);
	if (!files.empty())
		add_mp3s_to_list(files);
}

void WndMain::menu_file_edit() {
	if (!_lstFiles.item_selected_count()) [[unlikely]] {
		return; // necessary check because ENTER key will hit here, whether you have selected items or not
	}

	const vector<ui::ListView::Item> selItems = _lstFiles.item_selected();
	vector<id3v2::Tag> clonedTags{};
	clonedTags.reserve(selItems.size());
	for (auto &&selItem : selItems)
		clonedTags.emplace_back(selItem.data<const id3v2::Tag*>()->clone());

	WndEdit dlgEdit{clonedTags};
	ui::run_modal_dialog(this, dlgEdit);
	if (dlgEdit.ok()) { // DlgEdit will change the tags, but won't save them to disk
		for (size_t i = 0; i < selItems.size(); ++i) {
			const wstring mp3Path = selItems[i].text(0);
			if (auto res = clonedTags[i].save_to_file(mp3Path); !res) [[unlikely]] { // saving to disk will set padding to zero
				ui::msg_err(this, L"Saving failed",
					str::fmt(L"Failed to save MP3 file:\n%s\n\n%s", mp3Path, res.error()));
			}
			*selItems[i].data<id3v2::Tag*>() = std::move(clonedTags[i]); // update list view Tag object
			render_mp3_in_list(selItems[i]);
		}
	}
}

void WndMain::menu_file_resave() {
	const wstring msg = str::fmt(L"Do you want to rewrite the tags of %u file(s)?", _lstFiles.item_selected_count());
	if (ui::msg_ask(this, L"Save files", msg, L"&Rewrite")) [[likely]] {
		for (auto &&selItem : _lstFiles.item_selected()) {
			const wstring mp3Path = selItem.text(0);
			auto pTag = selItem.data<id3v2::Tag*>();
			if (auto res = pTag->save_to_file(mp3Path); !res) [[unlikely]] { // will set padding to zero
				ui::msg_err(this, L"Saving failed",
					str::fmt(L"Failed to save MP3 file:\n%s\n\n%s", mp3Path, res.error()));
				return;
			}
			render_mp3_in_list(selItem);
		}
	}
}

void WndMain::menu_del_pic(bool delRg) {
	const wd::StrView prompt = delRg
		? L"Do you want to remove picture and ReplayGain from %u file(s)?"
		: L"Do you want to remove picture from %u file(s)?";
	const wstring msg = str::fmt(prompt, _lstFiles.item_selected_count());

	if (ui::msg_ask(this, L"Remove frames", msg, L"&Remove")) [[likely]] {
		for (auto &&selItem : _lstFiles.item_selected()) {
			auto pTag = selItem.data<id3v2::Tag*>();
			pTag->delete_frames_by_name4(L"APIC");
			if (delRg)
				pTag->delete_replay_gain_frames();

			const wstring mp3Path = selItem.text(0);
			if (auto res = pTag->save_to_file(mp3Path); !res) [[unlikely]] { // will set padding to zero
				ui::msg_err(this, L"Saving failed",
					str::fmt(L"Failed to save MP3 file:\n%s\n\n%s", mp3Path, res.error()));
				return;
			}
			render_mp3_in_list(selItem);
		}
	}
}

void WndMain::update_titlebar_num_files(size_t numFiles) {
	set_wnd_title(str::fmt(L"ID3 Fit (%u/%u)",
		_lstFiles.item_selected_count(), numFiles));
}

void WndMain::sort_list() {
	if (_curSortCol == 0) {
		_lstFiles.item_sort({{0, _curSortDir}});
	} else { // on subsequent cols, the second sort criteria is the file path
		_lstFiles.item_sort({ {_curSortCol, _curSortDir}, {0, _curSortDir} });
	}
}

void WndMain::add_mp3s_to_list(const vector<wstring> &files) {
	vector<wstring> mp3s{};
	mp3s.reserve(files.size()); // arbitrary

	for (auto &&file : files) {
		if (path::is_dir(file)) {
			for (auto &&subFile : wd::DirIter{file}) { // go only 1 level deep
				if (str::ends_with_i(subFile.path, L".mp3"))
					mp3s.emplace_back(subFile.path);
			}
		} else {
			if (str::ends_with_i(file, L".mp3"))
				mp3s.emplace_back(file);
		}
	}

	if (mp3s.empty()) [[unlikely]] {
		return;
	}

	for (auto &&mp3 : mp3s)
		add_one_mp3_to_list(mp3);

	update_titlebar_num_files(_lstFiles.item_count());
	_lstFiles.col(0).set_width_to_fill();
	sort_list();
}

void WndMain::add_one_mp3_to_list(wd::StrView filePath) {
	if (ui::ListView::Item itemExisting = _lstFiles.item_find_i(filePath, 0); itemExisting.is_valid())
		itemExisting.remove(); // will fire LVN_DELETEITEM and free the stored tag

	auto resTag = id3v2::Tag::load(filePath);
	if (!resTag) [[unlikely]] {
		ui::msg_err(this, L"Tag loading failed",
			str::fmt(L"Failed loading ID3v2 tag from:\n%s\n\n%s", filePath, resTag.error()));
		return;
	}

	const ui::ListView::Item newItem = _lstFiles.item_add(filePath, 0);
	auto pTag = std::make_unique<id3v2::Tag>(std::move(*resTag)).release();
	newItem.set_data(pTag); // store tag; will be released in LVN_DELETEITEM
	render_mp3_in_list(newItem);
}

void WndMain::render_mp3_in_list(ui::ListView::Item item) const {
	auto pTag = item.data<const id3v2::Tag*>(); // retrieve stored tag
	const wstring mp3Path = item.text(0);
	const WCHAR *txtPic = pTag->has_apic_frame() ? L"\u2713" : L""; // checkmark symbol

	auto frameTxt = [&pTag](wd::StrView name4) -> wstring {
		const id3v2::Frame *pFrame = pTag->frame_by_name4(name4);
		return pFrame ? pFrame->as_simple_text() : L"";
	};

	item.set_text(0, mp3Path)
		.set_text(1, str::fmt(L"%u", pTag->padding()))
		.set_text(2, txtPic)
		.set_text(3, pTag->replay_gain_status())
		.set_text(4, frameTxt(L"TPE1"))
		.set_text(5, frameTxt(L"TYER"))
		.set_text(6, frameTxt(L"TALB"))
		.set_text(7, frameTxt(L"TRCK"))
		.set_text(8, frameTxt(L"TIT2"))
		.set_text(9, frameTxt(L"TCON"))
		.set_text(10, frameTxt(L"TPE3"))
		.set_text(11, frameTxt(L"TCOM"))
		.set_text(12, frameTxt(L"TEXT"))
		.set_text(13, frameTxt(L"TOPE"))
		.set_text(14, frameTxt(L"TEXT"))
		.set_text(15, frameTxt(L"COMM"));
}
