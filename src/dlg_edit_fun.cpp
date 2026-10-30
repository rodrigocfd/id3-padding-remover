#include "dlg_edit.hpp"
namespace ui = lib::ui;
using lib::Res;
using lib::Str;
using lib::StrVw;
using lib::Vec;

void DlgEdit::chk_click(WORD chkId) const {
	const ui::Edit txt{this, static_cast<WORD>(chkId + 1)};
	if (ui::CheckBox{this, chkId}.is_checked()) {
		txt.enable(true).focus();
	} else {
		txt.enable(false);
	}
}

void DlgEdit::txt_change(WORD txtId, bool isDropdownChange) {
	if (!_lstFrames.item_count())
		return; // prevents running before WM_INITDIALOG, because EN_CHANGE will hit for every field

	const Str text = isDropdownChange
		? _cmbGenre.item_selected().text()
		: ui::Edit{this, txtId}.text();

	const Str name4 = consts::FIELDS_NAME4[(txtId - id::TXT_ARTIST) / 2];
	for (auto &&tag : _tags) {
		if (id3v2::Frame *f = tag.frame_by_name4(name4); f) { // such frame already exists
			f->set_simple_text(text);
		} else { // non-existing frame, create new
			Res<id3v2::Frame> newF = id3v2::Frame::new_simple_text(name4, text);
			if (!newF) [[unlikely]] {
				ui::msg_err(this, L"Frame creation failed",
					lib::str::fmt(L"Failed to create simple text %s \"%s\" frame:\n%s", name4, text, newF.err_ref()));
				return;
			}
			tag.frames().append(newF.ok_move());
		}
	}
	fill_frames_list(); // update the text in the frames listview
}

void DlgEdit::menu_frame_move(bool isUp) {
	const ui::ListView::Item focusedItem = _lstFrames.item_focused();
	Vec<ui::ListView::Item> selItems = _lstFrames.item_selected();
	Vec<id3v2::Frame> &frames = _tags[0].frames();

	if (isUp) {
		for (auto &&selItem : selItems)
			lib::swap(frames[selItem.index()], frames[selItem.index() - 1]); // move frames within the tag
	} else {
		for (auto &&selItem : selItems.backwards())
			lib::swap(frames[selItem.index()], frames[selItem.index() + 1]);
		selItems.backwards();
	}
	fill_frames_list();

	for (auto &&selItem : selItems)
		_lstFrames.item(selItem.index() + (isUp ? -1 : 1)).select(true); // adjust the listview items selection
	if (focusedItem.is_valid())
		_lstFrames.item(focusedItem.index() + (isUp ? -1 : 1)).focus();
}

void DlgEdit::menu_frame_delete() {
	const Str msg = lib::str::fmt(L"Do you want to remove %u frame(s)?", _lstFrames.item_selected_count());
	if (!ui::msg_ask(this, L"Remove frames", msg, L"&Remove")) [[unlikely]] {
		return; // user cancelled
	}

	Vec<id3v2::Frame> &frames = _tags[0].frames(); // we're here solely with 1 tag being edited
	for (auto &&selItem : _lstFrames.item_selected().backwards())
		frames.extract(selItem.index());

	_lstFrames.item_del_all(); // necessary because fill_textboxes_and_pic() will trigger EN_CHANGE in all textboxes
	fill_textboxes_and_pic();
	fill_frames_list();
}

void DlgEdit::menu_pic_insert_new() {
	const Str imgPath = ui::file_open(this,
		L"JPEG images|*.jpg;*.jpeg|"
		L"PNG images |*.png|"
		L"All images |*.jpg;*.jpeg;*.png"
	);
	if (imgPath.is_empty())
		return; // user cancelled

	Res<Vec<BYTE>> resImgBytes = lib::file::read(imgPath);
	if (!resImgBytes) [[unlikely]] {
		ui::msg_err(this, L"Loading image",
			L"Reading image file failed:\n" + imgPath + L"\n\n" + resImgBytes.err_ref());
		return;
	}
	const Vec<BYTE> imageBytes = resImgBytes.ok_move();

	Str mimeType{};
	if (imgPath.ends_with_i(L".jpg") || imgPath.ends_with_i(L".jpeg")) {
		mimeType = L"image/jpeg";
	} else if (imgPath.ends_with_i(L".png")) {
		mimeType = L"image/png";
	} else [[unlikely]] {
		ui::msg_err(this, L"Bad image type",
			L"Images must be JPEG or PNG only.\nInvalid:\n" + imgPath);
		return;
	}

	for (auto &&tag : _tags) {
		if (id3v2::Frame *pFrame = tag.frame_by_name4(L"APIC"); pFrame) // already has APIC
			tag.delete_frames_by_name4(L"APIC"); // simply discard it

		tag.frames().append(id3v2::Frame::new_pic(imageBytes, mimeType));
	}

	_lstFrames.item_del_all(); // necessary because fill_textboxes_and_pic() will trigger EN_CHANGE in all textboxes
	fill_textboxes_and_pic();
	fill_frames_list();
}

void DlgEdit::menu_pic_export() const {
	if (const id3v2::BodyPicture *pApic = id3v2::same_apic_frame_across_all_tags(_tags); pApic) {
		Str savePath{};
		if (pApic->mime == L"image/jpeg") {
			savePath = ui::file_save(this,
				L"JPEG images|*.jpg|"
				L"All files  |*.*"
			);
		} else if (pApic->mime == L"image/png") {
			savePath = ui::file_save(this,
				L"PNG images|*.png|"
				L"All files |*.*"
			);
		} else {
			savePath = ui::file_save(this, L"All files|*.*");
		}
		if (!savePath.is_empty()) {
			if (Res<size_t> res = lib::file::write(savePath, pApic->bin); !res) [[unlikely]] {
				ui::msg_err(this, L"Exporting image",
					L"Exporting image failed:\n" + savePath + L"\n\n" + res.err_ref());
			}
		}
	}
}

void DlgEdit::menu_pic_delete() {
	size_t mp3sWithPic = 0;
	for (auto &&tag : _tags) {
		if (tag.frame_by_name4(L"APIC"))
			++mp3sWithPic;
	}
	if (!ui::msg_ask(this, L"Delete picture",
			lib::str::fmt(L"Delete picture from %u file(s)?", mp3sWithPic), L"&Delete"))
		return;

	for (auto &&tag : _tags)
		tag.delete_frames_by_name4(L"APIC");

	_lstFrames.item_del_all(); // necessary because fill_textboxes_and_pic() will trigger EN_CHANGE in all textboxes
	fill_textboxes_and_pic();
	fill_frames_list();
}

void DlgEdit::btn_uncheck() const {
	for (WORD i = 0; i < consts::FIELDS_NAME4.SZ; ++i) {
		const ui::CheckBox chk{this, static_cast<WORD>(id::CHK_ARTIST + i * 2)};
		chk.set_check_and_trigger(false);
	}
}

void DlgEdit::btn_ok() {
	for (WORD i = 0; i < consts::FIELDS_NAME4.SZ; ++i) {
		const ui::CheckBox chk{this, static_cast<WORD>(id::CHK_ARTIST + i * 2)};
		if (chk.is_checked()) {
			const ui::Edit txt{this, static_cast<WORD>(id::TXT_ARTIST + i * 2)};
			const Str newText = txt.text().trim_spaces(); // trim every textbox

			for (auto &&tag : _tags) {
				if (newText.is_empty()) { // checked, empty text means frame removal
					tag.delete_frames_by_name4(consts::FIELDS_NAME4[i]); // note: if TXXX, all will be removed
				} else { // checked, modify or create text frame
					if (id3v2::Frame *pFrame = tag.frame_by_name4(consts::FIELDS_NAME4[i]); pFrame) {
						pFrame->set_simple_text(newText); // set trimmed text
					} else {
						Res<id3v2::Frame> newFrame = id3v2::Frame::new_simple_text(consts::FIELDS_NAME4[i], newText);
						tag.frames().append(newFrame.ok_move());
					}
				}
			}
		}
	}

	PostMessageW(hwnd(), WM_CLOSE, 0, 0);
	_ok = true; // to be returned from the modal
}

void DlgEdit::fill_textboxes_and_pic() {
	for (WORD i = 0; i < consts::FIELDS_NAME4.SZ; ++i) { // APIC not listed here, just text fields
		const id3v2::Frame *pFrame = id3v2::same_frame_across_all_tags(consts::FIELDS_NAME4[i], _tags);
		const ui::CheckBox chk{this, static_cast<WORD>(id::CHK_ARTIST + i * 2)};
		const ui::Edit txt{this, static_cast<WORD>(id::TXT_ARTIST + i * 2)};

		if (!pFrame) { // if we don't have the same value across all files, show nothing
			chk.set_check_and_trigger(false);
			txt.set_text(L"");
		} else {
			chk.set_check_and_trigger(true); // will enable the textbox
			const Str ss = pFrame->as_simple_text();
			txt.set_text(ss);
		}
	}

	if (const id3v2::BodyPicture *pApic = id3v2::same_apic_frame_across_all_tags(_tags); pApic) { // do we have single APIC?
		if (Res<void> res = _bmpLoader.load(pApic->bin); !res) [[unlikely]] {
			ui::msg_err(this, L"Image loading", L"Image loading failed:\n" + res.err_ref());
			return;
		}
		_lblPicSize.set_text(lib::str::fmt(L"%u x %u pixels", _bmpLoader.cx, _bmpLoader.cy));
	} else {
		_bmpLoader.clear();
		_lblPicSize.set_text(_tags.size() == 1 ? L"(no picture)" : L"(multiple pictures)");
	}
	_wndPic.redraw();
}

void DlgEdit::fill_frames_list() const {
	_lstFrames.item_del_all();
	if (_tags.size() == 1) { // editing 1 tag
		_lstFrames.enable(true);
		for (auto &&f : _tags[0].frames()) {
			_lstFrames.item_add(f.name4())
				.set_text(1, f.as_simple_text());
		}
	} else { // editing multiple tags
		_lstFrames.item_add(L"")
			.set_text(1, lib::str::fmt(L"%u files...", _tags.size()));
		_lstFrames.enable(false);
	}
	_lstFrames.col(1).set_width_to_fill();
}
