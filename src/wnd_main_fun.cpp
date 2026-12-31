#include "wnd_main.h"
#include "wnd_edit.h"
using std::expected;
using std::vector;
using std::wstring;
namespace path = wd::path;
namespace str = wd::str;
namespace ui = wd::ui;

void WndMain::list_delete_item(const NMHDR &nm) const {
	auto nmlv = reinterpret_cast<const NMLISTVIEW&>(nm);
	auto pTag = reinterpret_cast<id3v2::Tag*>(nmlv.lParam);
	delete pTag;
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
	vector<wstring> files = ui::file_open_multi(this,
		L"MP3 audio files|*.mp3|"
		L"All files      |*.*"
	);
	if (!files.empty())
		add_mp3s_to_list(std::move(files));
}

void WndMain::menu_file_edit() {
	if (!_lstFiles.item_sel_count()) [[unlikely]] {
		return; // necessary check because ENTER key will hit here, whether you have selected items or not
	}

	vector<id3v2::Tag> clonedTags{};
	clonedTags.reserve(_lstFiles.item_sel_count());
	for (auto &&selItem : _lstFiles.item_sel_iter())
		clonedTags.emplace_back(selItem.data<const id3v2::Tag*>()->clone());

	WndEdit dlgEdit{clonedTags};
	ui::run_modal_dialog(this, dlgEdit);
	if (dlgEdit.ok()) // DlgEdit will change the tags, but won't save them to disk
		save_sel_tags_async(std::move(clonedTags), _lstFiles.col(0).sel_texts());
}

void WndMain::menu_file_resave() {
	const wstring msg = str::fmt(L"Do you want to rewrite the tags of %u file(s)?", _lstFiles.item_sel_count());
	if (!ui::msg_ask(this, L"Save files", msg, L"&Rewrite")) [[likely]] {
		return;
	}

	vector<id3v2::Tag> clonedTags{};
	clonedTags.reserve(_lstFiles.item_sel_count());
	for (auto &&selItem : _lstFiles.item_sel_iter())
		clonedTags.emplace_back(selItem.data<const id3v2::Tag*>()->clone());

	save_sel_tags_async(std::move(clonedTags), _lstFiles.col(0).sel_texts());
}

void WndMain::menu_del_pic(bool delRg) {
	const wd::StrView prompt = delRg
		? L"Do you want to remove picture and ReplayGain from %u file(s)?"
		: L"Do you want to remove picture from %u file(s)?";
	const wstring msg = str::fmt(prompt, _lstFiles.item_sel_count());

	if (!ui::msg_ask(this, L"Remove frames", msg, L"&Remove")) [[likely]] {
		return;
	}

	vector<id3v2::Tag> clonedTags{};
	clonedTags.reserve(_lstFiles.item_sel_count());
	for (auto &&selItem : _lstFiles.item_sel_iter()) {
		auto clonedTag = selItem.data<const id3v2::Tag*>()->clone();
		clonedTag.delete_frames_by_name4(L"APIC");
		if (delRg)
			clonedTag.delete_replay_gain_frames();
		clonedTags.emplace_back(std::move(clonedTag));
	}

	save_sel_tags_async(std::move(clonedTags), _lstFiles.col(0).sel_texts());
}

void WndMain::update_titlebar_num_files(size_t numFiles) {
	set_wnd_title(str::fmt(L"ID3 Fit (%u/%u)",
		_lstFiles.item_sel_count(), numFiles));
}

void WndMain::sort_list() {
	if (_curSortCol == 0) {
		_lstFiles.item_sort({{0, _curSortDir}});
	} else { // on subsequent cols, the second sort criteria is the file path
		_lstFiles.item_sort({ {_curSortCol, _curSortDir}, {0, _curSortDir} });
	}
}

void WndMain::add_mp3s_to_list(vector<wstring> files) {
	_lstFiles.enable(false);
	set_wait_cursor(true);

	id3v2::load_tags_async(
		std::move(files),
		[this](expected<vector<id3v2::TagAndPath>, wstring> resTags) -> void {
			ui_thread([
				this,
				resTags = std::move(resTags)
			]() mutable -> void {
				set_wait_cursor(false);
				_lstFiles.enable(true).focus();

				if (!resTags) [[unlikely]] {
					ui::msg_err(this, L"Error loading tags", str::fmt(L"Error loading tags\n%s", resTags.error()));
					return;
				}

				for (auto &&tagAndPath : *resTags) {
					if (ui::ListView::Item itemExisting = _lstFiles.item_find_i(tagAndPath.path, 0); itemExisting.is_valid())
						itemExisting.remove(); // will fire LVN_DELETEITEM and free the stored tag

					const ui::ListView::Item newItem = _lstFiles.item_add(tagAndPath.path, 0);
					auto pTag = new id3v2::Tag{std::move(tagAndPath.tag)}; // will be released in LVN_DELETEITEM
					newItem.set_data(pTag); // store tag
					render_mp3_in_list(newItem);
				}

				update_titlebar_num_files(_lstFiles.item_count());
				_lstFiles.col(0).set_width_to_fill();
				sort_list();
			});
		});
}

void WndMain::save_sel_tags_async(vector<id3v2::Tag> tags, vector<wstring> mp3Paths) {
	_lstFiles.enable(false);
	set_wait_cursor(true);

	id3v2::save_tags_async(
		std::move(mp3Paths),
		std::move(tags),
		[this](vector<expected<id3v2::Tag, wstring>> resTags) -> void {
			ui_thread([
				this,
				resTags = std::move(resTags)
			]() mutable -> void {
				set_wait_cursor(false);
				_lstFiles.enable(true).focus();

				wstring bigErrMsg{};
				size_t i = 0;

				for (auto &&selItem : _lstFiles.item_sel_iter()) {
					auto &resTag = resTags[i++];
					if (!resTag) [[unlikely]] {
						if (bigErrMsg.empty()) {
							bigErrMsg = L"Some errors occurred\n\n";
						} else {
							bigErrMsg.push_back(L'\n');
						}
						bigErrMsg.append(std::move(resTag.error()));
					} else [[likely]] {
						*selItem.data<id3v2::Tag*>() = std::move(*resTag); // update list view Tag object
						render_mp3_in_list(selItem);
					}
				}

				if (!bigErrMsg.empty()) [[unlikely]] {
					ui::msg_err(this, L"Save errors", bigErrMsg);
				}
			});
		});
}

void WndMain::render_mp3_in_list(ui::ListView::Item item) {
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
