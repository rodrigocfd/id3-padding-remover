#include "dlg_main.hpp"
#include "dlg_edit.hpp"
#include "id3v2/tag.hpp"
namespace ui = lib::ui;
using lib::Ptr;
using lib::Res;
using lib::Str;
using lib::StrVw;
using lib::Vec;

void DlgMain::list_delete_item(const NMHDR &nm) const {
	auto nmlv = reinterpret_cast<const NMLISTVIEW&>(nm);
	auto pTag = reinterpret_cast<id3v2::Tag*>(nmlv.lParam);
	Ptr<id3v2::Tag> p{pTag}; // will be freed
}

void DlgMain::list_header_lick(const NMHDR &nm) {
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

void DlgMain::menu_file_open() const {
	const Vec<Str> files = ui::file_open_multi(this,
		L"MP3 audio files|*.mp3|"
		L"All files      |*.*"
	);
	if (!files.is_empty())
		add_mp3s_to_list(files);
}

void DlgMain::menu_file_edit() {
	if (!_lstFiles.item_selected_count()) [[unlikely]] {
		return; // necessary check because ENTER key will hit here, whether you have selected items or not
	}

	const Vec<ui::ListView::Item> selItems = _lstFiles.item_selected();
	Vec<id3v2::Tag> clonedTags{};
	clonedTags.reserve(selItems.size());
	for (auto &&selItem : selItems)
		clonedTags.append( selItem.data<const id3v2::Tag*>()->clone() );

	DlgEdit dlgEdit{clonedTags};
	ui::run_modal_dialog(this, dlgEdit);
	if (dlgEdit.ok()) { // DlgEdit will change the tags, but won't save them to disk
		for (size_t i = 0; i < selItems.size(); ++i) {
			const Str mp3Path = selItems[i].text(0);
			if (Res<void> res = clonedTags[i].save_to_file(mp3Path); !res) [[unlikely]] { // saving to disk will set padding to zero
				ui::msg_err(this, L"Saving failed",
					L"Failed to save MP3 file:\n" + mp3Path + L"\n\n" + res.err_ref());
			}
			*selItems[i].data<id3v2::Tag*>() = lib::move(clonedTags[i]); // update list view Tag object
			render_mp3_in_list(selItems[i]);
		}
	}
}

void DlgMain::menu_file_resave() {
	const Str msg = lib::str::fmt(L"Do you want to rewrite the tags of %u file(s)?", _lstFiles.item_selected_count());
	if (ui::msg_ask(this, L"Save files", msg, L"&Rewrite")) [[likely]] {
		for (auto &&selItem : _lstFiles.item_selected()) {
			const Str mp3Path = selItem.text(0);
			auto pTag = selItem.data<id3v2::Tag*>();
			if (Res<void> res = pTag->save_to_file(mp3Path); !res) [[unlikely]] { // will set padding to zero
				ui::msg_err(this, L"Saving failed",
					L"Failed to save MP3 file:\n" + mp3Path + L"\n\n" + res.err_ref());
				return;
			}
			render_mp3_in_list(selItem);
		}
	}
}

void DlgMain::menu_del_pic(bool delRg) {
	const StrVw prompt = delRg
		? L"Do you want to remove picture and ReplayGain from %u file(s)?"
		: L"Do you want to remove picture from %u file(s)?";
	const Str msg = lib::str::fmt(prompt, _lstFiles.item_selected_count());

	if (ui::msg_ask(this, L"Remove frames", msg, L"&Remove")) [[likely]] {
		for (auto &&selItem : _lstFiles.item_selected()) {
			auto pTag = selItem.data<id3v2::Tag*>();
			pTag->delete_frames_by_name4(L"APIC");
			if (delRg)
				pTag->delete_replay_gain_frames();

			const Str mp3Path = selItem.text(0);
			if (Res<void> res = pTag->save_to_file(mp3Path); !res) [[unlikely]] { // will set padding to zero
				ui::msg_err(this, L"Saving failed",
					L"Failed to save MP3 file:\n" + mp3Path + L"\n\n" + res.err_ref());
				return;
			}
			render_mp3_in_list(selItem);
		}
	}
}

void DlgMain::update_titlebar_num_files(size_t numFiles) const {
	set_wnd_title(lib::str::fmt(L"ID3 Fit (%u/%u)",
		_lstFiles.item_selected_count(), numFiles));
}

void DlgMain::sort_list() const {
	if (_curSortCol == 0) {
		_lstFiles.sort({{0, _curSortDir}});
	} else { // on subsequent cols, the second sort criteria is the file path
		_lstFiles.sort({{_curSortCol, _curSortDir}, {0, _curSortDir}});
	}
}

void DlgMain::add_mp3s_to_list(const Vec<Str> &files) const {
	Vec<Str> mp3s{};
	mp3s.reserve(files.size()); // arbitrary

	for (auto &&file : files) {
		if (lib::file::is_dir(file)) {
			for (auto &&subFile : lib::DirEnumFlat{file}) { // go only 1 level deep
				if (subFile.ok_ref().ends_with_i(L".mp3"))
					mp3s.append(subFile.ok_ref());
			}
		} else {
			if (file.ends_with_i(L".mp3"))
				mp3s.append(file);
		}
	}

	if (mp3s.is_empty()) [[unlikely]] {
		return;
	}

	for (auto &&mp3 : mp3s)
		add_one_mp3_to_list(mp3);

	update_titlebar_num_files(_lstFiles.item_count());
	_lstFiles.col(0).set_width_to_fill();
	sort_list();
}

void DlgMain::add_one_mp3_to_list(StrVw filePath) const {
	if (ui::ListView::Item itemExisting = _lstFiles.item_find_i(filePath, 0); itemExisting.is_valid())
		itemExisting.del(); // will fire LVN_DELETEITEM and free the stored tag

	Res<id3v2::Tag> resTag = id3v2::Tag::new_load(filePath);
	if (!resTag) [[unlikely]] {
		ui::msg_err(this, L"Tag loading failed",
			L"Failed loading ID3v2 tag from:\n" + filePath + L"\n\n" + resTag.err_ref());
		return;
	}

	const ui::ListView::Item newItem = _lstFiles.item_add(filePath, 0);
	id3v2::Tag *pTag = lib::make_ptr<id3v2::Tag>(resTag.ok_move()).leak();
	newItem.set_data(pTag); // store tag; will be released in LVN_DELETEITEM
	render_mp3_in_list(newItem);
}

void DlgMain::render_mp3_in_list(ui::ListView::Item item) const {
	auto pTag = item.data<const id3v2::Tag*>(); // retrieve stored tag
	const Str mp3Path = item.text(0);
	const WCHAR *txtPic = pTag->has_apic_frame() ? L"\u2713" : L""; // checkmark symbol

	auto frameTxt = [&pTag](StrVw name4) -> Str {
		const id3v2::Frame *pFrame = pTag->frame_by_name4(name4);
		return pFrame ? pFrame->as_simple_text() : L"";
	};

	item.set_text(0, mp3Path)
		.set_text(1, lib::str::fmt(L"%u", pTag->padding()))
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
