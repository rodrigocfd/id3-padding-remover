#pragma once
#include "windlg/lib.h"
#include "id3v2/tag.h"
#include "wnd_pic.h"
#include "ids.h"

class WndEdit final : public wd::ui::BaseDialog {
public:
	explicit WndEdit(std::vector<id3v2::Tag> &tags) :
		BaseDialog{id::DLG_EDIT}, _tags{tags},
		_mnuFrames{}, _mnuPic{}, _bmpLoader{},
		_wndPic{_bmpLoader, _mnuPic} { }

	[[nodiscard]] constexpr bool ok() const { return _ok; }

private:
	bool on_init_dialog() override;
	void on_init_menu_popup(HMENU hMenu) override;
	bool on_command(WORD cmdId, WORD code) override;
	bool on_notify(NMHDR &nm) override;

	void chk_click(WORD chkId) const;
	void txt_change(WORD txtId, bool isDropdownChange);
	void menu_frame_move(bool isUp);
	void menu_frame_delete();
	void menu_pic_insert_new();
	void menu_pic_export() const;
	void menu_pic_delete();
	void btn_uncheck() const;
	void btn_ok();
	void fill_textboxes_and_pic();
	void fill_frames_list();

	std::vector<id3v2::Tag> &_tags;
	wd::ui::MenuResource _mnuFrames, _mnuPic;
	BmpLoader _bmpLoader;

	wd::ui::ComboBox _cmbGenre{this, id::CMB_GENRE};
	wd::ui::Button   _btnUncheck{this, id::BTN_UNCHECK};
	wd::ui::ListView _lstFrames{this, id::LST_FRAMES};
	wd::ui::Static   _lblPicSize{this, id::LBL_PICSIZE};
	WndPic           _wndPic;
	bool             _ok; // to be returned from the modal
};

namespace consts {

	// Fields array corresponds to the chcks and txts.
	const auto FIELDS_NAME4 = std::to_array<wd::StrView>({
		L"TPE1",
		L"TIT2",
		L"TIT3",
		L"TALB",
		L"TRCK",
		L"TYER",
		L"TCON",
		L"TPE3",
		L"TPUB",
		L"TOPE",
		L"TOAL",
		L"TORY",
		L"TCOM",
		L"TEXT",
		L"COMM",
	});

	const auto GENRES = std::to_array<wd::StrView>({
		L"Alternative rock",
		L"Axé",
		L"Black metal",
		L"Bluegrass",
		L"Blues",
		L"Blues rock",
		L"Brega",
		L"Britpop",
		L"Country",
		L"Dance",
		L"Death metal",
		L"Disco",
		L"Doom metal",
		L"Folk metal",
		L"Forró",
		L"Glam metal",
		L"Gothic metal",
		L"Grindcore",
		L"Groove metal",
		L"Grunge",
		L"Guitar rock",
		L"Hard rock",
		L"Hardcore",
		L"Heavy metal",
		L"Hip hop",
		L"Indie rock",
		L"Jazz",
		L"Manguebeat",
		L"Nu metal",
		L"Pop",
		L"Pop rock",
		L"Post-punk",
		L"Power ballad",
		L"Power metal",
		L"Progressive metal",
		L"Progressive rock",
		L"Psychedelic rock",
		L"Punk rock",
		L"R&B",
		L"Rap metal",
		L"Reggae",
		L"Rock",
		L"Samba",
		L"Sertanejo",
		L"Smooth jazz",
		L"Soul",
		L"Southern rock",
		L"Symphonic metal",
		L"Synthpop",
		L"Thrash metal",
		L"Viking metal",
	});

}
