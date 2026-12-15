#include "stdafx.h"
#include "LyricsPlayer.h"
#include "LyricsPlayerDlg.h"
#include "afxdialogex.h"




/*
// DirectShow erst NACH allen MFC-Headern einbinden -> keinerlei Makro-Konflikte!
#define NO_DSHOW_STRSAFE
#include <ddraw.h>
#include <dshow.h>
#pragma comment(lib, "strmiids.lib")
*/
// Media Foundation für native MP3-, FLAC-, OGG- & M4A-Wiedergabe unter Windows
#include <mfapi.h>
#include <mfidl.h>
#include <mferror.h>
#include <mfreadwrite.h>
#include <wincodec.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "mf.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "msimg32.lib")

#define IDC_INFO_DLG_CLOSE 9901


#ifdef _DEBUG
#define new DEBUG_NEW
#endif





BEGIN_MESSAGE_MAP(CWatermarkListBox, CListBox)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CCoverPreviewDlg, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONUP()
	ON_WM_KEYDOWN()
	ON_WM_CLOSE()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CTrackInfoDlg, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_VSCROLL()
	ON_WM_MOUSEWHEEL()
	ON_BN_CLICKED(IDC_INFO_DLG_CLOSE, &CTrackInfoDlg::OnBnClickedClose)
	ON_WM_KEYDOWN()
	ON_WM_CLOSE()
END_MESSAGE_MAP()


CLyricsPlayerDlg::CLyricsPlayerDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(IDD_LYRICSPLAYER_DIALOG, pParent),
	m_isDbWriting(false),
	m_watermarkAlpha(0.05f),
	m_bRepeatOnceUsed(false),
	m_lyricsFontName(L"Segoe UI"), m_lyricsFontSize(11), m_bLyricsBold(false), m_bLyricsItalic(false),
	m_pSpinnerGif(nullptr), m_hSpinnerMem(NULL), m_spinnerFrameCount(0), m_spinnerCurrentFrame(0), m_activeDownloadCount(0),
	m_bManualLrcEdit(false),
	m_marqueeOffsetX(0),
	m_pMediaSession(nullptr), m_pMediaSource(nullptr), m_bMfInitialized(false),
	m_dodecaAngleX(0.0), m_dodecaAngleY(0.0), m_dodecaAngleZ(0.0),
	m_waveCurrentPosMs(0), m_waveGenerationId(0),
	m_pEmbeddedCover(nullptr),
	m_isScanning(false),
	m_gdiplusToken(0), m_hIconPlay(NULL), m_hIconPause(NULL), m_hIconStop(NULL),
	m_hIconQuest(NULL), m_hIconApp(NULL), m_hLastSearchMatch(NULL), m_hPlayingItem(NULL),
	m_totalLengthMs(0), m_isPaused(false), m_isSearching(false),
	m_splitterX(350), m_isDraggingSplitter(false),
	m_volume(800), m_isDraggingPos(false),
	m_pScanDlg(nullptr), m_pWorkerThread(nullptr), m_bCancelThread(false),
	m_hLiveArtist(NULL), m_hLiveAlbum(NULL),
	m_eventBatchDone(FALSE, TRUE) { // Manual-Reset Event
	m_marqueeText = L"LyricsPlayer --- by Grounddog 12/2026 --- Violent Squirrel Production";
}



void CLyricsPlayerDlg::DoDataExchange(CDataExchange* pDX) {
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TREE_MUSIC, m_treeMusic);
	DDX_Control(pDX, IDC_PIC_COVER, m_picCover);
	DDX_Control(pDX, IDC_LIST_LYRICS, m_listLyrics);
	DDX_Control(pDX, IDC_BTN_PLAY, m_btnPlay);
	DDX_Control(pDX, IDC_BTN_PAUSE, m_btnPause);
	DDX_Control(pDX, IDC_BTN_STOP, m_btnStop);
	DDX_Control(pDX, IDC_EDIT_TIME, m_editTime);
	DDX_Control(pDX, IDC_EDIT_SEARCH, m_editSearch);
	DDX_Control(pDX, IDC_EDIT_TITLE, m_editTitle);
	DDX_Control(pDX, IDC_EDIT_ARTIST, m_editArtist);
	DDX_Control(pDX, IDC_EDIT_ALBUM, m_editAlbum);
	DDX_Control(pDX, IDC_EDIT_YEAR, m_editYear);
	DDX_Control(pDX, IDC_EDIT_GENRE, m_editGenre);
	DDX_Control(pDX, IDC_EDIT_TRACK, m_editTrack);
	DDX_Control(pDX, IDC_EDIT_COMPOSER, m_editComposer);
	DDX_Control(pDX, IDC_SLIDER_POS, m_sliderPos);
	DDX_Control(pDX, IDC_SLIDER_VOL, m_sliderVol);
	DDX_Control(pDX, IDC_CHECK_ITUNES, m_chkItunes);
	DDX_Control(pDX, IDC_CHECK_MUSICBRAINZ, m_chkMusicBrainz);
	DDX_Control(pDX, IDC_CHECK_DEEZER, m_chkDeezer);
	DDX_Control(pDX, IDC_CHECK_LRCGET, m_chkLrcGet);
	DDX_Control(pDX, IDC_EDIT_STATS, m_editStats);
	DDX_Control(pDX, IDC_BTN_SAVE_ID3, m_btnSaveId3);
	DDX_Control(pDX, IDC_STATIC_WAVEFORM, m_picWaveform);
	DDX_Control(pDX, IDC_EDIT_VOLUME, m_editVolume);
	DDX_Control(pDX, IDC_STATIC_DODECA, m_picDodeca);
	DDX_Control(pDX, IDC_STATIC_MARQUEE, m_picMarquee);
	DDX_Control(pDX, IDC_BTN_SET_TIMESTAMP, m_btnSetTimestamp);
	DDX_Control(pDX, IDC_BTN_SAVE_LRC, m_btnSaveLrc);
	DDX_Control(pDX, IDC_BTN_CLEAR_TIMESTAMPS, m_btnClearTimestamps);
	DDX_Control(pDX, IDC_STATIC_SPINNER, m_picSpinner);
	DDX_Control(pDX, IDC_COMBO_LYRICS_FONT, m_cmbLyricsFont);
	DDX_Control(pDX, IDC_COMBO_LYRICS_SIZE, m_cmbLyricsSize);
	DDX_Control(pDX, IDC_CHK_LYRICS_BOLD, m_chkLyricsBold);
	DDX_Control(pDX, IDC_CHK_LYRICS_ITALIC, m_chkLyricsItalic);
	DDX_Control(pDX, IDC_COMBO_PLAYMODE, m_cmbPlayMode);
	DDX_Control(pDX, IDC_SLIDER_WATERMARK_ALPHA, m_sliderWatermarkAlpha);
	DDX_Control(pDX, IDC_BTN_INFO, m_btnInfo);
}

BEGIN_MESSAGE_MAP(CLyricsPlayerDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_DESTROY()
	ON_WM_TIMER()
	ON_WM_SIZE()
	ON_WM_CTLCOLOR()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_SETCURSOR()
	ON_WM_HSCROLL()
	ON_WM_VSCROLL()
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_MUSIC, &CLyricsPlayerDlg::OnTvnSelchangedTreeMusic)
	ON_BN_CLICKED(IDC_BTN_SCAN, &CLyricsPlayerDlg::OnBnClickedBtnScan)
	ON_BN_CLICKED(IDC_BTN_PLAY, &CLyricsPlayerDlg::OnBnClickedBtnPlay)
	ON_BN_CLICKED(IDC_BTN_PAUSE, &CLyricsPlayerDlg::OnBnClickedBtnPause)
	ON_BN_CLICKED(IDC_BTN_STOP, &CLyricsPlayerDlg::OnBnClickedBtnStop)
	ON_EN_CHANGE(IDC_EDIT_SEARCH, &CLyricsPlayerDlg::OnEnChangeEditSearch)
	ON_MESSAGE(WM_USER_SCAN_INIT, &CLyricsPlayerDlg::OnScanInit)
	ON_MESSAGE(WM_USER_SCAN_TRACK, &CLyricsPlayerDlg::OnScanTrack)
	ON_MESSAGE(WM_USER_SCAN_FINISHED, &CLyricsPlayerDlg::OnScanFinished)
	ON_MESSAGE(WM_USER_SCAN_PROGRESS, &CLyricsPlayerDlg::OnScanProgress)
	ON_WM_CONTEXTMENU()
	ON_NOTIFY(NM_RCLICK, IDC_TREE_MUSIC, &CLyricsPlayerDlg::OnNMRclickTreeMusic)
	ON_COMMAND(ID_MENU_DELETE_COVER, &CLyricsPlayerDlg::OnDeleteCover)
	ON_COMMAND(ID_MENU_LOAD_COVER, &CLyricsPlayerDlg::OnLoadCover)
	ON_BN_CLICKED(IDC_BTN_UPDATE_LIB, &CLyricsPlayerDlg::OnBnClickedBtnUpdateLib)
	ON_COMMAND(ID_MENU_EMBED, &CLyricsPlayerDlg::OnEmbedMedia)
	ON_COMMAND(ID_MENU_LOAD_LYRICS, &CLyricsPlayerDlg::OnLoadLyrics)
	ON_BN_CLICKED(IDC_BTN_SAVE_ID3, &CLyricsPlayerDlg::OnBnClickedBtnSaveId3)
	ON_COMMAND(ID_MENU_CREATE_M3U, &CLyricsPlayerDlg::OnCreateM3u)
	ON_BN_CLICKED(IDC_BTN_CLEAR_DB, &CLyricsPlayerDlg::OnBnClickedBtnClearDb)
	ON_COMMAND(ID_MENU_CREATE_PDF, &CLyricsPlayerDlg::OnCreatePdf)
	ON_COMMAND(ID_MENU_DELETE_SONG, &CLyricsPlayerDlg::OnDeleteSong)
	ON_BN_CLICKED(IDC_BTN_SET_TIMESTAMP, &CLyricsPlayerDlg::OnBnClickedBtnSetTimestamp)
	ON_BN_CLICKED(IDC_BTN_SAVE_LRC, &CLyricsPlayerDlg::OnBnClickedBtnSaveLrc)
	ON_BN_CLICKED(IDC_BTN_CLEAR_TIMESTAMPS, &CLyricsPlayerDlg::OnBnClickedBtnClearTimestamps)
	ON_MESSAGE(WM_USER_COVER_LOADED, &CLyricsPlayerDlg::OnCoverLoaded)
	ON_MESSAGE(WM_USER_LYRICS_LOADED, &CLyricsPlayerDlg::OnLyricsLoaded)
	ON_CBN_SELCHANGE(IDC_COMBO_LYRICS_FONT, &CLyricsPlayerDlg::OnCbnSelchangeComboLyricsFont)
	ON_CBN_SELCHANGE(IDC_COMBO_LYRICS_SIZE, &CLyricsPlayerDlg::OnCbnSelchangeComboLyricsSize)
	ON_BN_CLICKED(IDC_CHK_LYRICS_BOLD, &CLyricsPlayerDlg::OnBnClickedChkLyricsBold)
	ON_BN_CLICKED(IDC_CHK_LYRICS_ITALIC, &CLyricsPlayerDlg::OnBnClickedChkLyricsItalic)
	ON_WM_ERASEBKGND()
	ON_CBN_SELCHANGE(IDC_COMBO_PLAYMODE, &CLyricsPlayerDlg::OnCbnSelchangeComboPlayMode)
	ON_BN_CLICKED(IDC_BTN_OPEN_DB, &CLyricsPlayerDlg::OnBnClickedBtnOpenDb)
	ON_MESSAGE(WM_USER_NET_ACTIVITY, &CLyricsPlayerDlg::OnNetActivity)
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_CHECK_ITUNES, &CLyricsPlayerDlg::OnBnClickedOnlineSourceCheck)
	ON_BN_CLICKED(IDC_CHECK_MUSICBRAINZ, &CLyricsPlayerDlg::OnBnClickedOnlineSourceCheck)
	ON_BN_CLICKED(IDC_CHECK_DEEZER, &CLyricsPlayerDlg::OnBnClickedOnlineSourceCheck)
	ON_BN_CLICKED(IDC_CHECK_LRCGET, &CLyricsPlayerDlg::OnBnClickedOnlineSourceCheck)
	ON_WM_SETCURSOR()
	ON_BN_CLICKED(IDC_BTN_INFO, &CLyricsPlayerDlg::OnBnClickedBtnInfo)
END_MESSAGE_MAP()







void CLyricsPlayerDlg::OnSize(UINT nType, int cx, int cy) {
	CDialogEx::OnSize(nType, cx, cy);
	if (m_picCover.GetSafeHwnd() != NULL) {
		Invalidate(); // Cover an der neuen Position neu zeichnen
	}
	UpdateLayout();
}




std::string CLyricsPlayerDlg::ToUtf8(const CString& wideStr) {
	if (wideStr.IsEmpty()) return "";
	int len = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, NULL, 0, NULL, NULL);
	std::string utf8(len - 1, '\0');
	WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, &utf8[0], len, NULL, NULL);
	return utf8;
}

CString CLyricsPlayerDlg::FromUtf8(const char* utf8Str) {
	if (!utf8Str || !*utf8Str) return L"";
	int len = MultiByteToWideChar(CP_UTF8, 0, utf8Str, -1, NULL, 0);
	CString wideStr;
	MultiByteToWideChar(CP_UTF8, 0, utf8Str, -1, wideStr.GetBuffer(len), len);
	wideStr.ReleaseBuffer();
	return wideStr;
}



BOOL CLyricsPlayerDlg::OnInitDialog() {
	CDialogEx::OnInitDialog();

	HICON hAppIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	SetIcon(hAppIcon, TRUE);
	SetIcon(hAppIcon, FALSE);

	// 0. GDI+ initialisieren (zwingend erforderlich für Dodekaeder, Cover & Spinner-GIF)
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, NULL);

	if (m_btnInfo.GetSafeHwnd()) {
		m_btnInfo.ModifyStyle(0, BS_BITMAP);

		CBitmap rawBmp;
		if (rawBmp.LoadBitmap(IDB_INFO)) {
			BITMAP bm = { 0 };
			rawBmp.GetBitmap(&bm);

			CClientDC dcScreen(this);
			CDC srcDC, dstDC;
			srcDC.CreateCompatibleDC(&dcScreen);
			dstDC.CreateCompatibleDC(&dcScreen);

			CBitmap* pOldSrc = srcDC.SelectObject(&rawBmp);

			m_bmpInfo.DeleteObject();
			m_bmpInfo.CreateCompatibleBitmap(&dcScreen, 16, 16);
			CBitmap* pOldDst = dstDC.SelectObject(&m_bmpInfo);

			// Button-Hintergrund füllen & Bitmap sauber auf 16x16 skalieren
			dstDC.FillSolidRect(0, 0, 16, 16, GetSysColor(COLOR_BTNFACE));
			dstDC.SetStretchBltMode(HALFTONE);
			dstDC.StretchBlt(0, 0, 16, 16, &srcDC, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);

			dstDC.SelectObject(pOldDst);
			srcDC.SelectObject(pOldSrc);

			m_btnInfo.SetBitmap(m_bmpInfo);
		}
	}



	if (m_picSpinner.GetSafeHwnd()) {
		m_picSpinner.ModifyStyle(0, SS_NOTIFY);
		m_picSpinner.ShowWindow(SW_SHOW);
	}
	//LoadAnimatedSpinnerGif(IDR_GIF_LOADING);

	m_listLyrics.SetWatermark(IDB_BMP_BUCH, COLOR_PARCHMENT, COLOR_TEXT_TIME);

	// 1. Globale Farb-Pinsel & Standard-Bitmap erstellen
	m_blackBrush.CreateSolidBrush(COLOR_BG_MAIN);
	m_orangeBrush.CreateSolidBrush(COLOR_GROUP_ORANGE);
	m_parchmentBrush.CreateSolidBrush(COLOR_PARCHMENT);
	m_bmpNoteDefault.LoadBitmap(IDB_BMP_NOTE2);

	// 2. Windows-Theme für alle GroupBoxen deaktivieren
	if (GetDlgItem(IDC_GROUP_PLAYER))  SetWindowTheme(GetDlgItem(IDC_GROUP_PLAYER)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_GROUP_SCAN))    SetWindowTheme(GetDlgItem(IDC_GROUP_SCAN)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_GROUP_ID3INFO)) SetWindowTheme(GetDlgItem(IDC_GROUP_ID3INFO)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_GROUP_ONLINE))  SetWindowTheme(GetDlgItem(IDC_GROUP_ONLINE)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_GROUP_VOLUME))  SetWindowTheme(GetDlgItem(IDC_GROUP_VOLUME)->GetSafeHwnd(), L"", L"");

	// Windows-Theme für Radio-Buttons & Checkboxen deaktivieren, damit OnCtlColor greift
	if (GetDlgItem(IDC_CHECK_ITUNES))      SetWindowTheme(GetDlgItem(IDC_CHECK_ITUNES)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_CHECK_MUSICBRAINZ)) SetWindowTheme(GetDlgItem(IDC_CHECK_MUSICBRAINZ)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_CHECK_DEEZER))      SetWindowTheme(GetDlgItem(IDC_CHECK_DEEZER)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_CHECK_LRCGET))      SetWindowTheme(GetDlgItem(IDC_CHECK_LRCGET)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_CHK_LYRICS_BOLD))   SetWindowTheme(GetDlgItem(IDC_CHK_LYRICS_BOLD)->GetSafeHwnd(), L"", L"");
	if (GetDlgItem(IDC_CHK_LYRICS_ITALIC)) SetWindowTheme(GetDlgItem(IDC_CHK_LYRICS_ITALIC)->GetSafeHwnd(), L"", L"");

	// 3. TreeView-Farben & ImageList initialisieren
	SetWindowTheme(m_treeMusic.GetSafeHwnd(), L"", L"");
	m_treeMusic.SetBkColor(COLOR_PARCHMENT);
	m_treeMusic.SetTextColor(COLOR_TEXT_TIME);

	m_imageList.Create(32, 32, ILC_COLOR32 | ILC_MASK, 4, 32);
	m_imageList.Add(AfxGetApp()->LoadIcon(IDI_ICON_VINYL)); // Index 0: Interpret
	m_imageList.Add(AfxGetApp()->LoadIcon(IDI_ICON_NOTE));  // Index 1: Titel
	m_imageList.Add(AfxGetApp()->LoadIcon(IDI_ICON_QUEST)); // Index 2: Standard-Cover
	m_treeMusic.SetImageList(&m_imageList, TVSIL_NORMAL);

	// 4. Player-Icons & 16x16 Save-Icon laden
	m_hIconPlay = static_cast<HICON>(LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_PLAY), IMAGE_ICON, 24, 24, LR_DEFAULTCOLOR));
	m_hIconPause = static_cast<HICON>(LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_PAUSE), IMAGE_ICON, 24, 24, LR_DEFAULTCOLOR));
	m_hIconStop = static_cast<HICON>(LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_STOP), IMAGE_ICON, 24, 24, LR_DEFAULTCOLOR));
	m_hIconSave = static_cast<HICON>(LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_SAVE), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));

	if (m_hIconPlay)  m_btnPlay.SetIcon(m_hIconPlay);
	if (m_hIconPause) m_btnPause.SetIcon(m_hIconPause);
	if (m_hIconStop)  m_btnStop.SetIcon(m_hIconStop);
	if (m_hIconSave)  m_btnSaveId3.SetIcon(m_hIconSave);

	if (m_hIconSave && m_btnSaveLrc.GetSafeHwnd()) {
		m_btnSaveLrc.SetIcon(m_hIconSave);
	}
	UpdateLrcEditorButtonStates();

	// 5. Slider-Bereiche & Anfangswerte setzen
	if (m_cmbPlayMode.GetSafeHwnd()) {
		m_cmbPlayMode.ResetContent();
		m_cmbPlayMode.AddString(L"Normal");     // Index 0 (Default)
		m_cmbPlayMode.AddString(L"Repeat");     // Index 1
		m_cmbPlayMode.AddString(L"Repeat 1x");  // Index 2
		m_cmbPlayMode.AddString(L"Shuffle");    // Index 3
		m_cmbPlayMode.SetCurSel(0);
	}

	m_sliderPos.SetRange(0, 1000);
	m_sliderPos.SetPos(0);

	m_sliderVol.SetRange(0, 1000);
	m_sliderVol.SetPos(m_volume);
	m_editTime.SetWindowText(L"00:00 / 00:00");
	m_editSearch.SetCueBanner(L"Suche nach Interpret, Album oder Titel...", TRUE);

	// 6. Datenbankpfad bestimmen, Datenbank & Einstellungen laden
	// 6. Zuletzt geöffnete Datenbank bestimmen, Datenbank & Einstellungen laden
	//wchar_t exePath[MAX_PATH] = { 0 };
	//GetModuleFileName(NULL, exePath, MAX_PATH);
	//fs::path dbPath = fs::path(exePath).parent_path() / L"MusicLibrary.db";
	//m_dbPathUtf8 = ToUtf8(dbPath.c_str());
	CString activeDbPath = LoadLastDatabasePath();
	m_dbPathUtf8 = ToUtf8(activeDbPath);


	InitDatabase();
	LoadSettings();
	LoadIniAppearanceSettings();
	PopulateLyricsFontControls();
	ApplyVolume();
	UpdateLibraryStats();

	// 7. Platzhalter-Controls für Wellenform, Dodekaeder & Marquee ausblenden + Marquee-Font erstellen
	if (m_picWaveform.GetSafeHwnd()) m_picWaveform.ShowWindow(SW_HIDE);
	if (m_picDodeca.GetSafeHwnd())   m_picDodeca.ShowWindow(SW_HIDE);
	if (m_picMarquee.GetSafeHwnd())  m_picMarquee.ShowWindow(SW_HIDE);

	m_fontMarquee.CreatePointFont(110, L"Courier");
	LOGFONT lf = { 0 };
	m_fontMarquee.GetLogFont(&lf);
	lf.lfWeight = FW_BOLD;
	m_fontMarquee.DeleteObject();
	m_fontMarquee.CreateFontIndirect(&lf);

	// 8. Ausgangspositionen für das dynamische Resize-Layout merken
	CRect treeRect;
	m_treeMusic.GetWindowRect(&treeRect);
	ScreenToClient(&treeRect);
	m_splitterX = treeRect.right + 4;

	int rightStartX = m_splitterX + 10;
	CWnd* pChild = GetWindow(GW_CHILD);
	while (pChild != NULL) {
		UINT id = pChild->GetDlgCtrlID();
		if (id != IDC_EDIT_SEARCH && id != IDC_TREE_MUSIC && id != IDC_EDIT_STATS) {
			CRect rc;
			pChild->GetWindowRect(&rc);
			ScreenToClient(&rc);
			rc.OffsetRect(-rightStartX, 0);
			m_initialRightRects[id] = rc;
		}
		pChild = pChild->GetNextWindow();
	}
	UpdateLayout();

	// 9. Tooltips erstellen
	if (m_toolTip.Create(this, TTS_ALWAYSTIP)) {
		m_toolTip.SetMaxTipWidth(350);
		if (CWnd* pBtnScan = GetDlgItem(IDC_BTN_SCAN)) {
			m_toolTip.AddTool(pBtnScan, L"Musikverzeichnis auswählen und neue Audiodateien in die Datenbank einlesen.");
		}
		if (CWnd* pBtnUpdate = GetDlgItem(IDC_BTN_UPDATE_LIB)) {
			m_toolTip.AddTool(pBtnUpdate, L"Gesamte Datenbank durchsuchen und fehlende Album-Cover (cover.jpg / Folder.jpg) sowie Songtexte (.lrc) herunterladen.");
		}
		if (CWnd* pBtnClear = GetDlgItem(IDC_BTN_CLEAR_DB)) {
			m_toolTip.AddTool(pBtnClear, L"Datenbank löschen.");
		}
		if (CWnd* pBtnTimestamp = GetDlgItem(IDC_BTN_SET_TIMESTAMP)) {
			m_toolTip.AddTool(pBtnTimestamp, L"Setzt einen Zeitstempel. (Man kann auch die Leertaste drücken).");
		}
		if (CWnd* pBtnClear = GetDlgItem(IDC_BTN_CLEAR_TIMESTAMPS)) {
			m_toolTip.AddTool(pBtnClear, L"Löscht alle Zeitstempel.");
		}
		if (CWnd* pBtnSaveLrc = GetDlgItem(IDC_BTN_SAVE_LRC)) {
			m_toolTip.AddTool(pBtnSaveLrc, L"Speichert die Lyrics in eine .lrc Datei.");
		}
		if (m_picSpinner.GetSafeHwnd()) {
			m_toolTip.AddTool(&m_picSpinner, L"Kein Online download");
		}
		const wchar_t* szFontTip = L"Font für die Lyrics einstellen.";
		if (m_cmbLyricsFont.GetSafeHwnd())   m_toolTip.AddTool(&m_cmbLyricsFont, szFontTip);
		if (m_cmbLyricsSize.GetSafeHwnd())   m_toolTip.AddTool(&m_cmbLyricsSize, szFontTip);
		if (m_chkLyricsBold.GetSafeHwnd())   m_toolTip.AddTool(&m_chkLyricsBold, szFontTip);
		if (m_chkLyricsItalic.GetSafeHwnd()) m_toolTip.AddTool(&m_chkLyricsItalic, szFontTip);
		if (m_cmbPlayMode.GetSafeHwnd()) m_toolTip.AddTool(&m_cmbPlayMode, L"Wiedergabemodus (Normal, Repeat, Repeat 1x, Shuffle)");
		if (CWnd* pBtnOpenDb = GetDlgItem(IDC_BTN_OPEN_DB)) m_toolTip.AddTool(pBtnOpenDb, L"Bestehende Datenbank öffnen oder neue .db-Datei anlegen.");
		m_toolTip.AddTool(&m_sliderWatermarkAlpha, L"Transparenz des Hintergrundbildes einstellen.");

		m_toolTip.Activate(TRUE);
	}

	// 10. Timer starten (Timer 2 = DB-Laden, Timer 3 = Dodekaeder, Timer 4 = Lauftext) & maximieren
	SetTimer(2, 50, NULL);
	SetTimer(3, 30, NULL);
	SetTimer(4, 25, NULL);

	ShowWindow(SW_MAXIMIZE);
	return TRUE;
}



void CLyricsPlayerDlg::InitDatabase() {
	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		const char* createTablesSql =
			"CREATE TABLE IF NOT EXISTS Tracks ("
			"ID INTEGER PRIMARY KEY AUTOINCREMENT, "
			"Artist TEXT, Album TEXT, Title TEXT, FilePath TEXT UNIQUE);"
			"CREATE TABLE IF NOT EXISTS Settings ("
			"Key TEXT PRIMARY KEY, Value INTEGER);";

		char* errMsg = nullptr;
		if (sqlite3_exec(db, createTablesSql, NULL, NULL, &errMsg) != SQLITE_OK) {
			AfxMessageBox(FromUtf8(errMsg));
			sqlite3_free(errMsg);
		}
		sqlite3_close(db);
	}
}

void CLyricsPlayerDlg::OnBnClickedBtnScan() {
	if (m_pWorkerThread != nullptr) return;

	CString selectedPath;
	IFileOpenDialog* pfd = nullptr;
	if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd)))) {
		DWORD dwOptions = 0;
		if (SUCCEEDED(pfd->GetOptions(&dwOptions))) {
			pfd->SetOptions((dwOptions | FOS_PICKFOLDERS) & ~FOS_FORCEFILESYSTEM);
		}
		pfd->SetTitle(L"Musikordner zum Scannen auswählen");

		if (SUCCEEDED(pfd->Show(GetSafeHwnd()))) {
			IShellItem* psi = nullptr;
			if (SUCCEEDED(pfd->GetResult(&psi))) {
				// 1. Direkter Dateisystempfad (normaler Ordner)
				PWSTR pszPath = nullptr;
				if (SUCCEEDED(psi->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath != nullptr) {
					selectedPath = pszPath;
					CoTaskMemFree(pszPath);
				}
				else {
					// 2. Windows-Bibliothek (z. B. "Musik") -> Hinterlegten Ordner auslesen
					IShellLibrary* pLib = nullptr;
					if (SUCCEEDED(SHLoadLibraryFromItem(psi, STGM_READ, IID_PPV_ARGS(&pLib)))) {
						IShellItemArray* pItems = nullptr;
						if (SUCCEEDED(pLib->GetFolders(LFF_FORCEFILESYSTEM, IID_PPV_ARGS(&pItems)))) {
							DWORD count = 0;
							if (SUCCEEDED(pItems->GetCount(&count)) && count > 0) {
								IShellItem* pFolderItem = nullptr;
								if (SUCCEEDED(pItems->GetItemAt(0, &pFolderItem))) {
									if (SUCCEEDED(pFolderItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath != nullptr) {
										selectedPath = pszPath;
										CoTaskMemFree(pszPath);
									}
									pFolderItem->Release();
								}
							}
							pItems->Release();
						}
						pLib->Release();
					}

					// 3. Fallback für Standard-Musikbibliothek
					if (selectedPath.IsEmpty()) {
						PWSTR pMusicPath = nullptr;
						if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Music, 0, NULL, &pMusicPath))) {
							selectedPath = pMusicPath;
							CoTaskMemFree(pMusicPath);
						}
					}
				}
				psi->Release();
			}
		}
		pfd->Release();
	}

	// Hauptfenster aktiv im Vordergrund halten
	SetForegroundWindow();
	BringWindowToTop();

	selectedPath.Trim();
	if (selectedPath.IsEmpty()) {
		return;
	}

	if (GetDlgItem(IDC_BTN_SCAN))       GetDlgItem(IDC_BTN_SCAN)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_UPDATE_LIB)) GetDlgItem(IDC_BTN_UPDATE_LIB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_CLEAR_DB))   GetDlgItem(IDC_BTN_CLEAR_DB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_OPEN_DB))    GetDlgItem(IDC_BTN_OPEN_DB)->EnableWindow(FALSE);

	m_isScanning = true;
	m_isDbWriting = false;

	BeginWaitCursor();

	// Popup-Dialog anzeigen (Abbrechen-Button beim Scannen ausgeblendet)
	if (m_pScanDlg == nullptr) {
		m_pScanDlg = new CScanProgressDlg(this);
		m_pScanDlg->Create(IDD_SCAN_DIALOG, this);
		m_pScanDlg->SetAllowClose(false); // Während Suche & DB-Schreiben nicht schließbar!
		m_pScanDlg->ShowCancelButton(false);
		m_pScanDlg->SetStatusText(L"Suche MP3/Flac/Ogg/m4a-Dateien...");
		m_pScanDlg->SetTotalFiles(100);
		m_pScanDlg->CenterWindow(this);
		m_pScanDlg->ShowWindow(SW_SHOW);
		m_pScanDlg->UpdateWindow();
	}


	CString* pSelectedFolder = new CString(selectedPath);
	auto* pParams = new std::pair<CLyricsPlayerDlg*, CString*>(this, pSelectedFolder);
	m_bCancelThread = false;
	m_isDbWriting = true;
	m_pWorkerThread = AfxBeginThread(ScanAndLoadThreadProc, pParams);
}



void CLyricsPlayerDlg::ScanDirectoryToDatabase(const CString& rootPath) {
	fs::path root(rootPath.GetString());
	if (!fs::exists(root) || !fs::is_directory(root)) return;

	std::vector<fs::path> foundFiles;
	for (fs::recursive_directory_iterator it(root); it != fs::recursive_directory_iterator(); ++it) {
		if (!fs::is_regular_file(it->status())) continue;

		std::wstring ext = it->path().extension().wstring();
		std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
		if (ext == L".mp3") {
			foundFiles.push_back(it->path());
		}
	}

	if (foundFiles.empty()) {
		AfxMessageBox(L"Keine MP3-Dateien im gewählten Verzeichnis gefunden.");
		return;
	}

	// Popup-Dialog erstellen und zentriert anzeigen
	CScanProgressDlg scanDlg(this);
	scanDlg.Create(IDD_SCAN_DIALOG, this);
	scanDlg.CenterWindow(this);
	scanDlg.ShowWindow(SW_SHOW);
	scanDlg.SetTotalFiles(static_cast<int>(foundFiles.size()));

	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) != SQLITE_OK) {
		scanDlg.DestroyWindow();
		AfxMessageBox(L"SQLite-Datenbank konnte nicht geöffnet werden.");
		return;
	}

	sqlite3_exec(db, "BEGIN TRANSACTION;", NULL, NULL, NULL);
	const char* insertSql = "INSERT OR IGNORE INTO Tracks (Artist, Album, Title, FilePath) VALUES (?, ?, ?, ?);";
	sqlite3_stmt* stmt = nullptr;

	if (sqlite3_prepare_v2(db, insertSql, -1, &stmt, NULL) == SQLITE_OK) {
		int total = static_cast<int>(foundFiles.size());
		for (int i = 0; i < total; ++i) {
			const fs::path& trackPath = foundFiles[i];
			fs::path albumPath = trackPath.parent_path();
			fs::path artistPath = albumPath.parent_path();

			CString title = trackPath.stem().c_str();
			CString album = albumPath.filename().c_str();
			CString artist = artistPath.filename().c_str();
			CString fullPath = trackPath.c_str();

			if (album.IsEmpty()) album = L"Unbekanntes Album";
			if (artist.IsEmpty()) artist = L"Unbekannter Interpret";

			std::string uArtist = ToUtf8(artist);
			std::string uAlbum = ToUtf8(album);
			std::string uTitle = ToUtf8(title);
			std::string uPath = ToUtf8(fullPath);

			sqlite3_bind_text(stmt, 1, uArtist.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(stmt, 2, uAlbum.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(stmt, 3, uTitle.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_text(stmt, 4, uPath.c_str(), -1, SQLITE_TRANSIENT);

			sqlite3_step(stmt);
			sqlite3_reset(stmt);

			// Popup-ProgressBar & Zähler-Editfeld aktualisieren
			if (i % 5 == 0 || i == total - 1) {
				scanDlg.UpdateProgress(i + 1, total);
				MSG msg;
				while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
					TranslateMessage(&msg);
					DispatchMessage(&msg);
				}
			}
		}
		sqlite3_finalize(stmt);
	}

	sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
	sqlite3_close(db);

	// Popup-Dialog am Ende automatisch schließen
	scanDlg.DestroyWindow();
}



int CLyricsPlayerDlg::AddAlbumCoverToImageList(const CString& albumFolderPath) {
	CString coverPath = albumFolderPath + L"\\cover.jpg";
	if (!fs::exists(coverPath.GetString())) {
		return 2; // Index 2 = quest.ico (Fallback für fehlendes Cover)
	}

	Gdiplus::Bitmap srcImage(coverPath);
	if (srcImage.GetLastStatus() != Gdiplus::Ok) {
		return 2;
	}

	Gdiplus::Bitmap scaledBmp(64, 64, PixelFormat32bppARGB);
	Gdiplus::Graphics graphics(&scaledBmp);
	graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
	graphics.DrawImage(&srcImage, 0, 0, 64, 64);

	HBITMAP hBmp = NULL;
	scaledBmp.GetHBITMAP(Gdiplus::Color(0, 0, 0), &hBmp);
	if (hBmp == NULL) return 2;

	CBitmap cBmp;
	cBmp.Attach(hBmp);
	int imageIndex = m_imageList.Add(&cBmp, RGB(0, 0, 0));
	cBmp.DeleteObject();

	return (imageIndex != -1) ? imageIndex : 2;
}


void CLyricsPlayerDlg::LoadTreeFromDatabase() {
	ClearTreeAndMemory();

	if (m_pWorkerThread != nullptr) return;
	GetDlgItem(IDC_BTN_UPDATE_LIB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_SCAN))       GetDlgItem(IDC_BTN_SCAN)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_UPDATE_LIB)) GetDlgItem(IDC_BTN_UPDATE_LIB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_CLEAR_DB))   GetDlgItem(IDC_BTN_CLEAR_DB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_OPEN_DB)) GetDlgItem(IDC_BTN_OPEN_DB)->EnableWindow(FALSE);


	// Scan-Button sperren, solange aus der DB geladen wird
	if (CWnd* pBtnScan = GetDlgItem(IDC_BTN_SCAN)) {
		pBtnScan->EnableWindow(FALSE);
	}

	PrepareTreeForLiveLoad();
	m_bCancelThread = false;
	m_pWorkerThread = AfxBeginThread(LoadOnlyThreadProc, this);
}



/*
void CLyricsPlayerDlg::LoadTreeFromDatabase() {
	FreeTreeData(m_treeMusic.GetRootItem());
	m_treeMusic.DeleteAllItems();
	m_hLastSearchMatch = NULL;
	m_hPlayingItem = NULL;

	// ImageList zurücksetzen
	while (m_imageList.GetImageCount() > 0) {
		m_imageList.Remove(0);
	}

	// Index 0: vinyl.ico (für Interpreten)
	HICON hVinylIcon = static_cast<HICON>(LoadImage(
		AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_VINYL), IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR));
	int vinylIdx = (hVinylIcon != NULL) ? m_imageList.Add(hVinylIcon) : 0;
	if (hVinylIcon != NULL) DestroyIcon(hVinylIcon);

	// Index 1: note.ico (für Musikdateien)
	HICON hNoteIcon = static_cast<HICON>(LoadImage(
		AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_NOTE), IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR));
	int noteIdx = (hNoteIcon != NULL) ? m_imageList.Add(hNoteIcon) : 0;
	if (hNoteIcon != NULL) DestroyIcon(hNoteIcon);

	// Index 2: quest.ico (für Alben ohne cover.jpg)
	HICON hQuestIcon = static_cast<HICON>(LoadImage(
		AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_QUEST), IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR));
	if (hQuestIcon != NULL) {
		m_imageList.Add(hQuestIcon);
		DestroyIcon(hQuestIcon);
	}

	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) != SQLITE_OK) return;

	// 1. Gesamtanzahl der Einträge für die ProgressBar ermitteln
	int totalTracks = 0;
	sqlite3_stmt* countStmt = nullptr;
	if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM Tracks;", -1, &countStmt, NULL) == SQLITE_OK) {
		if (sqlite3_step(countStmt) == SQLITE_ROW) {
			totalTracks = sqlite3_column_int(countStmt, 0);
		}
		sqlite3_finalize(countStmt);
	}

	if (totalTracks == 0) {
		sqlite3_close(db);
		return;
	}

	// 2. Popup-Dialog anzeigen
	CScanProgressDlg progressDlg(this);
	progressDlg.Create(IDD_SCAN_DIALOG, this);
	progressDlg.SetStatusText(L"Musikdatenbank wird geladen...");
	progressDlg.CenterWindow(this);
	progressDlg.ShowWindow(SW_SHOW);
	progressDlg.SetTotalFiles(totalTracks);

	// Zeichenvorgang des TreeViews während des Befüllens pausieren (deutlich schneller!)
	m_treeMusic.SetRedraw(FALSE);

	const char* querySql = "SELECT Artist, Album, Title, FilePath FROM Tracks ORDER BY Artist COLLATE NOCASE ASC, Album COLLATE NOCASE ASC, Title COLLATE NOCASE ASC;";
	sqlite3_stmt* stmt = nullptr;

	if (sqlite3_prepare_v2(db, querySql, -1, &stmt, NULL) == SQLITE_OK) {
		CString lastArtist, lastAlbum;
		HTREEITEM hArtist = NULL;
		HTREEITEM hAlbum = NULL;
		int currentCount = 0;

		while (sqlite3_step(stmt) == SQLITE_ROW) {
			currentCount++;

			CString artist = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
			CString album = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
			CString title = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
			CString filePath = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));

			if (artist != lastArtist) {
				hArtist = m_treeMusic.InsertItem(artist, vinylIdx, vinylIdx);
				lastArtist = artist;
				lastAlbum.Empty();
			}

			if (album != lastAlbum) {
				fs::path p(filePath.GetString());
				CString albumFolder = p.parent_path().c_str();
				int coverIdx = AddAlbumCoverToImageList(albumFolder);

				hAlbum = m_treeMusic.InsertItem(album, coverIdx, coverIdx, hArtist);
				lastAlbum = album;
			}

			HTREEITEM hTrack = m_treeMusic.InsertItem(title, noteIdx, noteIdx, hAlbum);
			CString* pFullPath = new CString(filePath);
			m_treeMusic.SetItemData(hTrack, reinterpret_cast<DWORD_PTR>(pFullPath));

			// ProgressBar und Zähler-Editfeld aktualisieren
			if (currentCount % 10 == 0 || currentCount == totalTracks) {
				progressDlg.UpdateProgress(currentCount, totalTracks);
				MSG msg;
				while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
					TranslateMessage(&msg);
					DispatchMessage(&msg);
				}
			}
		}
		sqlite3_finalize(stmt);
	}

	sqlite3_close(db);

	// TreeView wieder freigeben und Popup schließen
	m_treeMusic.SetRedraw(TRUE);
	m_treeMusic.Invalidate();
	progressDlg.DestroyWindow();
}
*/


void CLyricsPlayerDlg::OnDestroy() {

//	KillTimer(5);
/*	if (m_pSpinnerGif != nullptr) {
		delete m_pSpinnerGif;
		m_pSpinnerGif = nullptr;
	}
	if (m_hSpinnerMem != NULL) {
		GlobalFree(m_hSpinnerMem);
		m_hSpinnerMem = NULL;
	}*/

	KillTimer(5);
	for (size_t i = 0; i < m_spinnerFrames.size(); ++i) {
		if (m_spinnerFrames[i] != NULL) DeleteObject(m_spinnerFrames[i]);
	}
	m_spinnerFrames.clear();


	if (m_listLyrics.m_pWatermarkBmp != nullptr) {
		delete m_listLyrics.m_pWatermarkBmp;
		m_listLyrics.m_pWatermarkBmp = nullptr;
	}

	if (m_pEmbeddedCover != nullptr) {
		delete m_pEmbeddedCover;
		m_pEmbeddedCover = nullptr;
	}


	MFShutdown();
	CleanupMediaFoundation();
//	CleanupDirectShow();
	delete m_pEmbeddedCover;
	m_bCancelThread = true;
	m_eventBatchDone.SetEvent(); // Weckt den Thread sofort auf, falls er gerade wartet
	if (m_pWorkerThread != nullptr) {
		WaitForSingleObject(m_pWorkerThread->m_hThread, 2000);
		m_pWorkerThread = nullptr;
	}

	if (m_pScanDlg != nullptr) {
		m_pScanDlg->DestroyWindow();
		delete m_pScanDlg;
		m_pScanDlg = nullptr;
	}

	KillTimer(3);
	KillTimer(1);
	KillTimer(4);

	SaveSettings();
	//mciSendString(L"close mp3player", NULL, 0, NULL);
	CleanupMediaFoundation();
	if (m_bMfInitialized) {
		MFShutdown();
		m_bMfInitialized = false;
	}

	FreeTreeData(m_treeMusic.GetRootItem());

	if (m_hIconPlay)  DestroyIcon(m_hIconPlay);
	if (m_hIconPause) DestroyIcon(m_hIconPause);
	if (m_hIconStop)  DestroyIcon(m_hIconStop);
	if (m_hIconSave) DestroyIcon(m_hIconSave);


	if (m_gdiplusToken != 0) {
		Gdiplus::GdiplusShutdown(m_gdiplusToken);
	}
	CDialogEx::OnDestroy();
}

void CLyricsPlayerDlg::FreeTreeData(HTREEITEM hItem) {
	while (hItem != NULL) {
		CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hItem));
		if (pPath != nullptr) {
			delete pPath;
			m_treeMusic.SetItemData(hItem, 0);
		}
		if (m_treeMusic.ItemHasChildren(hItem)) {
			FreeTreeData(m_treeMusic.GetChildItem(hItem));
		}
		hItem = m_treeMusic.GetNextSiblingItem(hItem);
	}
}



CString CLyricsPlayerDlg::FormatTimeMs(long ms) {
	if (ms < 0) ms = 0;
	long totalSeconds = ms / 1000;
	long minutes = totalSeconds / 60;
	long seconds = totalSeconds % 60;

	CString str;
	str.Format(L"%02ld:%02ld", minutes, seconds);
	return str;
}




void CLyricsPlayerDlg::OnBnClickedBtnPlay() {
	if (m_pMediaSession && m_isPaused) {
		PROPVARIANT varStart;
		PropVariantInit(&varStart);
		m_pMediaSession->Start(&GUID_NULL, &varStart);
		PropVariantClear(&varStart);
		m_isPaused = false;
		SetTimer(1, 100, NULL);
	}
	else if (!m_currentMp3Path.IsEmpty()) {
		PlayMp3(m_currentMp3Path);
	}
	UpdateLrcEditorButtonStates();
}

void CLyricsPlayerDlg::OnBnClickedBtnPause() {
	if (m_pMediaSession && !m_isPaused) {
		m_pMediaSession->Pause();
		m_isPaused = true;
	}
	UpdateLrcEditorButtonStates();
}

void CLyricsPlayerDlg::OnBnClickedBtnStop() {
	KillTimer(1);
	if (m_pMediaSession) {
		m_pMediaSession->Stop();
	}
	m_isPaused = false;
	m_sliderPos.SetPos(0);

	CString timeText;
	timeText.Format(L"00:00 / %s", FormatTimeMs(m_totalLengthMs));
	m_editTime.SetWindowText(timeText);
	m_listLyrics.SetCurSel(-1);

	m_marqueeText = L"LyricsPlayer --- by Grounddog 12/2026 --- Violent Squirrel Production";
	UpdateLrcEditorButtonStates();
}






void CLyricsPlayerDlg::CleanupMediaFoundation() {
	if (m_pMediaSession) {
		m_pMediaSession->Stop();
		m_pMediaSession->Close();
		m_pMediaSession->Shutdown();
		m_pMediaSession->Release();
		m_pMediaSession = nullptr;
	}
	if (m_pMediaSource) {
		m_pMediaSource->Shutdown();
		m_pMediaSource->Release();
		m_pMediaSource = nullptr;
	}
}

HRESULT CLyricsPlayerDlg::CreatePlaybackTopology(IMFMediaSource* pSource, IMFTopology** ppTopology) {
	IMFTopology* pTopology = nullptr;
	IMFPresentationDescriptor* pPD = nullptr;
	DWORD cSourceStreams = 0;

	HRESULT hr = MFCreateTopology(&pTopology);
	if (FAILED(hr)) return hr;

	hr = pSource->CreatePresentationDescriptor(&pPD);
	if (SUCCEEDED(hr)) {
		hr = pPD->GetStreamDescriptorCount(&cSourceStreams);
	}

	for (DWORD i = 0; SUCCEEDED(hr) && i < cSourceStreams; i++) {
		BOOL fSelected = FALSE;
		IMFStreamDescriptor* pSD = nullptr;
		hr = pPD->GetStreamDescriptorByIndex(i, &fSelected, &pSD);

		if (SUCCEEDED(hr) && fSelected) {
			IMFActivate* pSinkActivate = nullptr;
			IMFTopologyNode* pSourceNode = nullptr;
			IMFTopologyNode* pOutputNode = nullptr;

			// Audio-Renderer (SAR) als Ausgabeziel erstellen
			hr = MFCreateAudioRendererActivate(&pSinkActivate);

			if (SUCCEEDED(hr)) hr = MFCreateTopologyNode(MF_TOPOLOGY_SOURCESTREAM_NODE, &pSourceNode);
			if (SUCCEEDED(hr)) hr = pSourceNode->SetUnknown(MF_TOPONODE_SOURCE, pSource);
			if (SUCCEEDED(hr)) hr = pSourceNode->SetUnknown(MF_TOPONODE_PRESENTATION_DESCRIPTOR, pPD);
			if (SUCCEEDED(hr)) hr = pSourceNode->SetUnknown(MF_TOPONODE_STREAM_DESCRIPTOR, pSD);
			if (SUCCEEDED(hr)) hr = pTopology->AddNode(pSourceNode);

			if (SUCCEEDED(hr)) hr = MFCreateTopologyNode(MF_TOPOLOGY_OUTPUT_NODE, &pOutputNode);
			if (SUCCEEDED(hr)) hr = pOutputNode->SetObject(pSinkActivate);
			if (SUCCEEDED(hr)) hr = pTopology->AddNode(pOutputNode);

			if (SUCCEEDED(hr)) hr = pSourceNode->ConnectOutput(0, pOutputNode, 0);

			if (pSinkActivate) pSinkActivate->Release();
			if (pSourceNode)   pSourceNode->Release();
			if (pOutputNode)   pOutputNode->Release();
		}
		if (pSD) pSD->Release();
	}

	if (SUCCEEDED(hr)) {
		*ppTopology = pTopology;
		(*ppTopology)->AddRef();
	}
	if (pTopology) pTopology->Release();
	if (pPD)       pPD->Release();
	return hr;
}

void CLyricsPlayerDlg::PlayMp3(const CString& mp3Path) {
	KillTimer(1);
	CleanupMediaFoundation();

	m_currentMp3Path = mp3Path;
	m_isPaused = false;
	m_totalLengthMs = 0;

	if (!m_bMfInitialized) {
		if (SUCCEEDED(MFStartup(MF_VERSION))) {
			m_bMfInitialized = true;
		}
	}

	// 1. Media Session & Source Resolver erstellen (lädt MP3, FLAC, OGG & M4A nativ)
	HRESULT hr = MFCreateMediaSession(NULL, &m_pMediaSession);
	IMFSourceResolver* pResolver = nullptr;
	if (SUCCEEDED(hr)) {
		hr = MFCreateSourceResolver(&pResolver);
	}

	MF_OBJECT_TYPE objType = MF_OBJECT_INVALID;
	IUnknown* pSourceUnk = nullptr;
	if (SUCCEEDED(hr)) {
		hr = pResolver->CreateObjectFromURL(mp3Path, MF_RESOLUTION_MEDIASOURCE, NULL, &objType, &pSourceUnk);
	}
	if (pResolver) pResolver->Release();

	if (FAILED(hr) || !pSourceUnk) {
		CleanupMediaFoundation();
		CString msg;
		msg.Format(L"Audiodatei konnte nicht geladen werden:\n%s", mp3Path);
		AfxMessageBox(msg, MB_ICONERROR);
		return;
	}

	pSourceUnk->QueryInterface(IID_IMFMediaSource, (void**)&m_pMediaSource);
	pSourceUnk->Release();

	// 2. Gesamtlänge in Millisekunden aus PresentationDescriptor lesen
	IMFPresentationDescriptor* pPD = nullptr;
	if (SUCCEEDED(m_pMediaSource->CreatePresentationDescriptor(&pPD))) {
		UINT64 duration100ns = 0;
		if (SUCCEEDED(pPD->GetUINT64(MF_PD_DURATION, &duration100ns))) {
			m_totalLengthMs = static_cast<long>(duration100ns / 10000);
		}
		pPD->Release();
	}

	// 3. Topologie verbinden & Wiedergabe starten
	IMFTopology* pTopology = nullptr;
	hr = CreatePlaybackTopology(m_pMediaSource, &pTopology);
	if (SUCCEEDED(hr) && pTopology) {
		m_pMediaSession->SetTopology(0, pTopology);
		pTopology->Release();

		PROPVARIANT varStart;
		PropVariantInit(&varStart);
		m_pMediaSession->Start(&GUID_NULL, &varStart);
		PropVariantClear(&varStart);
	}

	ApplyVolume();
	m_sliderPos.SetPos(0);

	CString timeText;
	timeText.Format(L"00:00 / %s", FormatTimeMs(m_totalLengthMs));
	m_editTime.SetWindowText(timeText);

	// Lauftext um aktuellen Künstler und Titel ergänzen
	Mp3TagInfo playTags = ReadAudioTags(mp3Path);
	CString dispArtist = playTags.artist;
	CString dispTitle = playTags.title;
	dispArtist.Trim();
	dispTitle.Trim();

	if (dispTitle.IsEmpty()) {
		fs::path p(mp3Path.GetString());
		dispTitle = p.stem().c_str();
	}

	if (!dispArtist.IsEmpty()) {
		m_marqueeText.Format(L"LyricsPlayer --- by Grounddog 12/2026 --- Violent Squirrel Production --- %s - %s",
			dispArtist, dispTitle);
	}
	else {
		m_marqueeText.Format(L"LyricsPlayer --- by Grounddog 12/2026 --- Violent Squirrel Production --- %s",
			dispTitle);
	}


	StartWaveformExtraction(mp3Path);
	SetTimer(1, 30, NULL); // 50 ms (20 FPS) für besonders flüssiges Scrollen

	UpdateLrcEditorButtonStates();
}





void CLyricsPlayerDlg::DisplayCover(const CString& folderPath) {
	m_currentCoverPath = folderPath + L"\\cover.jpg";
	Invalidate();
}

void CLyricsPlayerDlg::OnPaint() {
	CPaintDC paintDC(this);
	CMemDC memDC(paintDC, this); // Double-Buffering gegen Flackern
	CDC& dc = memDC.GetDC();

	CRect clientRect;
	GetClientRect(&clientRect);

	// 1. Gesamten Dialog-Hintergrund füllen
	dc.FillSolidRect(&clientRect, COLOR_BG_MAIN);

	// 2. Vertikale Splitter-Leiste im 3D-Look (Hellgrau / Dunkelgrau / Hellgrau) zeichnen
	if (!m_splitterRect.IsRectEmpty()) {
		int x = m_splitterRect.left;
		int y = m_splitterRect.top;
		int h = m_splitterRect.Height();
		int w = m_splitterRect.Width();

		int edgeW = (w >= 6) ? 2 : 1; // 2 Pixel Außenkante bei 6 Pixel Gesamtbreite

									  // Linke Kante: Hellgrau
		dc.FillSolidRect(x, y, edgeW, h, COLOR_SPLITTER_LIGHT);

		// Mitte: Dunkelgrau
		dc.FillSolidRect(x + edgeW, y, w - 2 * edgeW, h, COLOR_SPLITTER_DARK);

		// Rechte Kante: Hellgrau
		dc.FillSolidRect(x + w - edgeW, y, edgeW, h, COLOR_SPLITTER_LIGHT);
	}


	// 3. Innenflächen der vier GroupBoxen füllen
	int groupIDs[] = { IDC_GROUP_PLAYER, IDC_GROUP_SCAN, IDC_GROUP_ID3INFO, IDC_GROUP_ONLINE, IDC_GROUP_VOLUME };
	for (int i = 0; i < 4; ++i) {
		CWnd* pGroup = GetDlgItem(groupIDs[i]);
		if (pGroup != nullptr) {
			CRect grpRect;
			pGroup->GetWindowRect(&grpRect);
			ScreenToClient(&grpRect);
			grpRect.top += 8;
			dc.FillSolidRect(&grpRect, COLOR_GROUP_ORANGE);
		}
	}

	// 4. Cover-Bereich zeichnen
	CRect coverRect;
	m_picCover.GetWindowRect(&coverRect);
	ScreenToClient(&coverRect);
	dc.FillSolidRect(&coverRect, COLOR_GROUP_ORANGE);


	if (!m_currentCoverPath.IsEmpty() && m_currentCoverPath != L"APIC" && m_currentCoverPath != L"NONE" && fs::exists(m_currentCoverPath.GetString())) {
		// Priorität 1: Lokale cover.jpg
		Gdiplus::Graphics graphics(dc.GetSafeHdc());
		Gdiplus::Image image(m_currentCoverPath);
		graphics.DrawImage(&image, coverRect.left, coverRect.top, coverRect.Width(), coverRect.Height());
	}
	else if (m_pEmbeddedCover != nullptr) {
		// Priorität 2: Eingebettetes Cover aus der Audiodatei
		Gdiplus::Graphics graphics(dc.GetSafeHdc());
		graphics.DrawImage(m_pEmbeddedCover, coverRect.left, coverRect.top, coverRect.Width(), coverRect.Height());
	}
	else if (m_bmpNoteDefault.GetSafeHandle() != NULL) {
		// Priorität 3: Standard-Bitmap IDB_BMP_NOTE anzeigen
		BITMAP bm = { 0 };
		m_bmpNoteDefault.GetBitmap(&bm);

		CDC memBmpDC;
		memBmpDC.CreateCompatibleDC(&dc);
		CBitmap* pOldBmp = memBmpDC.SelectObject(&m_bmpNoteDefault);

		int oldMode = dc.SetStretchBltMode(HALFTONE);
		dc.StretchBlt(coverRect.left, coverRect.top, coverRect.Width(), coverRect.Height(),
			&memBmpDC, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
		dc.SetStretchBltMode(oldMode);

		memBmpDC.SelectObject(pOldBmp);
	}

	if (m_picWaveform.GetSafeHwnd()) {
		CRect waveRect;
		m_picWaveform.GetWindowRect(&waveRect);
		ScreenToClient(&waveRect);
		DrawScrollingWaveform(dc, waveRect);
	}

	if (m_picDodeca.GetSafeHwnd()) {
		CRect dodecaRect;
		m_picDodeca.GetWindowRect(&dodecaRect);
		ScreenToClient(&dodecaRect);
		DrawRotatingDodecahedron(dc, dodecaRect);
	}
	if (m_picMarquee.GetSafeHwnd()) {
		CRect marqueeRect;
		m_picMarquee.GetWindowRect(&marqueeRect);
		ScreenToClient(&marqueeRect);
		DrawScrollingMarquee(dc, marqueeRect);
	}
	if (m_picSpinner.GetSafeHwnd()) {
		CRect rc;
		m_picSpinner.GetWindowRect(&rc);
		ScreenToClient(&rc);
		DrawSpinnerFrame(dc, rc);
	}


}






HBRUSH CLyricsPlayerDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
	HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);

	int ctrlID = pWnd->GetDlgCtrlID();

	// 1. Pergament-Felder
	// Zeitanzeige (IDC_EDIT_TIME) mit schwarzer Schrift auf Pergament-Hintergrund
	if (ctrlID == IDC_EDIT_TIME || ctrlID == IDC_EDIT_STATS || ctrlID == IDC_EDIT_TRACK ||
		ctrlID == IDC_EDIT_TITLE || ctrlID == IDC_EDIT_ARTIST || ctrlID == IDC_EDIT_ALBUM ||
		ctrlID == IDC_EDIT_YEAR || ctrlID == IDC_EDIT_GENRE || ctrlID == IDC_EDIT_TRACK ||
		ctrlID == IDC_EDIT_COMPOSER || ctrlID == IDC_EDIT_SEARCH) {
		pDC->SetTextColor(COLOR_TEXT_TIME);
		pDC->SetBkColor(COLOR_PARCHMENT);
		return m_parchmentBrush;
	}

	// Restliche Pergament-Felder
	if (ctrlID == IDC_LIST_LYRICS) {
		pDC->SetTextColor(COLOR_TEXT_TIME);
		pDC->SetBkColor(COLOR_PARCHMENT);
//		return m_parchmentBrush;
		return (HBRUSH)GetStockObject(NULL_BRUSH);
	}


	// 2. GroupBoxen selbst
	if (ctrlID == IDC_GROUP_PLAYER || ctrlID == IDC_GROUP_SCAN ||
		ctrlID == IDC_GROUP_ID3INFO || ctrlID == IDC_GROUP_ONLINE || ctrlID == IDC_GROUP_VOLUME) {
		pDC->SetTextColor(COLOR_TEXT_LIGHT);
		pDC->SetBkColor(COLOR_GROUP_ORANGE);
		return m_orangeBrush;
	}

	// 3. Alle Static-Labels & Checkboxen innerhalb einer der 4 GroupBoxen
	if (nCtlColor == CTLCOLOR_STATIC) {
		CRect ctrlRect;
		pWnd->GetWindowRect(&ctrlRect);
		CPoint center = ctrlRect.CenterPoint();

		int groupIDs[] = { IDC_GROUP_PLAYER, IDC_GROUP_SCAN, IDC_GROUP_ID3INFO, IDC_GROUP_ONLINE, IDC_GROUP_VOLUME };
		for (int i = 0; i < 4; ++i) {
			CWnd* pGroup = GetDlgItem(groupIDs[i]);
			if (pGroup != nullptr) {
				CRect grpRect;
				pGroup->GetWindowRect(&grpRect);
				if (grpRect.PtInRect(center)) {
					pDC->SetTextColor(COLOR_TEXT_LIGHT);
					pDC->SetBkColor(COLOR_GROUP_ORANGE);
					return m_orangeBrush;
				}
			}
		}
	}


	// 4. Restliche statische Texte außerhalb der Boxen und Dialog-Hintergrund in Gelb (mit schwarzer Schrift)
	if (nCtlColor == CTLCOLOR_STATIC || nCtlColor == CTLCOLOR_DLG) {
		pDC->SetTextColor(COLOR_TEXT_DARK);
		pDC->SetBkColor(COLOR_BG_MAIN);
		return m_blackBrush;
	}


	// Slider in der orangen Player-GroupBox ebenfalls orange hinterlegen
	if (ctrlID == IDC_SLIDER_POS || ctrlID == IDC_SLIDER_VOL) {
		pDC->SetBkColor(COLOR_GROUP_ORANGE);
		return m_orangeBrush;
	}

	return hbr;
}





HTREEITEM CLyricsPlayerDlg::FindBestTreeMatch(HTREEITEM hItem, const CString& searchLower, HTREEITEM& bestContainsMatch) {
	while (hItem != NULL) {
		CString itemText = m_treeMusic.GetItemText(hItem);
		itemText.MakeLower();

		// 1. Beste Übereinstimmung: Text beginnt exakt mit der Suche
		if (itemText.Find(searchLower) == 0) {
			return hItem;
		}

		// 2. Zweitbeste Übereinstimmung: Text enthält die Suche irgendwo
		if (bestContainsMatch == NULL && itemText.Find(searchLower) != -1) {
			bestContainsMatch = hItem;
		}

		// Rekursiv in Unterknoten (Alben / Titel) weitersuchen
		if (m_treeMusic.ItemHasChildren(hItem)) {
			HTREEITEM hChildMatch = FindBestTreeMatch(m_treeMusic.GetChildItem(hItem), searchLower, bestContainsMatch);
			if (hChildMatch != NULL) {
				return hChildMatch;
			}
		}

		hItem = m_treeMusic.GetNextSiblingItem(hItem);
	}
	return NULL;
}



BOOL CLyricsPlayerDlg::PreTranslateMessage(MSG* pMsg) {
	if (m_toolTip.GetSafeHwnd() != NULL) {
		m_toolTip.RelayEvent(pMsg);
	}

	if (pMsg->message == WM_KEYDOWN) {
		if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE) {
			return TRUE;
		}

		// Leertaste setzt einen Zeitstempel, wenn der Button aktiv ist und kein Edit-Feld den Fokus hat
		if (pMsg->wParam == VK_SPACE) {
			CWnd* pFocus = GetFocus();
			bool isEditFocused = false;
			if (pFocus != nullptr) {
				wchar_t className[32] = { 0 };
				GetClassName(pFocus->GetSafeHwnd(), className, 32);
				if (_wcsicmp(className, L"Edit") == 0) {
					isEditFocused = true;
				}
			}

			if (!isEditFocused && m_btnSetTimestamp.GetSafeHwnd() && m_btnSetTimestamp.IsWindowEnabled()) {
				OnBnClickedBtnSetTimestamp();
				return TRUE; // Verhindert, dass die Leertaste zusätzlich einen fokussierten Button klickt
			}
		}
	}

	return CDialogEx::PreTranslateMessage(pMsg);
}





// In LyricsPlayerDlg.h unter private: ergänzen:
// HTREEITEM m_hLastSearchMatch = NULL;

void CLyricsPlayerDlg::OnEnChangeEditSearch() {
	CString searchText;
	m_editSearch.GetWindowText(searchText);
	searchText.Trim();

	// Vorherige Fett-Markierung zurücksetzen
	if (m_hLastSearchMatch != NULL) {
		m_treeMusic.SetItemState(m_hLastSearchMatch, 0, TVIS_BOLD);
		m_hLastSearchMatch = NULL;
	}

	if (searchText.IsEmpty()) return;

	searchText.MakeLower();
	HTREEITEM bestContainsMatch = NULL;
	HTREEITEM hMatch = FindBestTreeMatch(m_treeMusic.GetRootItem(), searchText, bestContainsMatch);

	if (hMatch == NULL) {
		hMatch = bestContainsMatch;
	}

	if (hMatch != NULL) {
		m_isSearching = true;
		m_treeMusic.EnsureVisible(hMatch);
		m_treeMusic.SelectItem(hMatch);
		m_treeMusic.SetItemState(hMatch, TVIS_BOLD, TVIS_BOLD); // Treffer fett hervorheben
		m_hLastSearchMatch = hMatch;
		m_isSearching = false;
	}
}


void CLyricsPlayerDlg::ClearId3Edits() {
	m_editTitle.SetWindowText(L"");
	m_editArtist.SetWindowText(L"");
	m_editAlbum.SetWindowText(L"");
	m_editYear.SetWindowText(L"");
	m_editGenre.SetWindowText(L"");
	m_editTrack.SetWindowText(L"");
	m_editComposer.SetWindowText(L"");
}


void CLyricsPlayerDlg::OnTvnSelchangedTreeMusic(NMHDR *pNMHDR, LRESULT *pResult) {
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;

	if (m_isSearching) return;

	HTREEITEM hSelected = m_treeMusic.GetSelectedItem();
	if (hSelected == NULL) return;

	CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hSelected));

	// --- FALL 1: Ein ALBUM- oder INTERPRETEN-Knoten wurde angeklickt (kein Track-Pfad) ---
	if (pTrackPath == nullptr || pTrackPath->IsEmpty()) {
		// Wiedergabe stoppen, ID3-Felder & Lyrics leeren
		OnBnClickedBtnStop();
		ClearId3Edits();
		m_lyrics.clear();
		m_listLyrics.ResetContent();
		m_listLyrics.Invalidate(FALSE);
		UpdateLrcEditorButtonStates();

		// Verzögert aufklappen, damit die Scrollbar-Verschiebung den laufenden Mausklick nicht ablenkt
		m_treeMusic.PostMessage(TVM_EXPAND, TVE_EXPAND, reinterpret_cast<LPARAM>(hSelected));

		// Wenn ein Album-Knoten angeklickt wurde -> nur Album-Cover anzeigen (Edits bleiben leer)
		HTREEITEM hParent = m_treeMusic.GetParentItem(hSelected);
		if (hParent != NULL) {
			HTREEITEM hFirstTrack = m_treeMusic.GetChildItem(hSelected);
			if (hFirstTrack != NULL) {
				CString* pFirstPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hFirstTrack));
				if (pFirstPath != nullptr && !pFirstPath->IsEmpty()) {
					LoadCoverForTrack(*pFirstPath);
				}
			}
		}
		return;
	}

	// --- FALL 2: Ein einzelner TITEL wurde ausgewählt ---
	CString audioPath = *pTrackPath;
	m_hPlayingItem = hSelected;

	// 1. Tags (Titel, Interpret, Album, Jahr, Genre, Track, Komponist) auslesen & anzeigen
	Mp3TagInfo tags = ReadAudioTags(audioPath);
	m_editTitle.SetWindowText(tags.title);
	m_editArtist.SetWindowText(tags.artist);
	m_editAlbum.SetWindowText(tags.album);
	m_editYear.SetWindowText(tags.year);
	m_editGenre.SetWindowText(tags.genre);
	m_editTrack.SetWindowText(tags.track);
	m_editComposer.SetWindowText(tags.composer);

	// 2. Album-Cover laden (lokale cover.jpg/Folder.jpg oder eingebettetes Cover)
	LoadCoverForTrack(audioPath);

	// 3. Lyrics bevorzugt aus der externen .lrc-Datei laden (Fallback: eingebettete Lyrics)
	m_lyrics.clear();
	m_listLyrics.ResetContent();
	m_bManualLrcEdit = false;

	fs::path lrcPath(audioPath.GetString());
	lrcPath.replace_extension(L".lrc");

	std::error_code ec;
	if (fs::exists(lrcPath, ec) && fs::is_regular_file(lrcPath, ec)) {
		LoadLrcFile(lrcPath.c_str());
	}
	else {
		LoadEmbeddedLyricsFromAudio(audioPath);
	}

	if (m_lyrics.empty()) {
		m_listLyrics.AddString(L"Keine Lyrics gefunden");
		m_listLyrics.Invalidate(FALSE);
	}

	// 4. Wiedergabe starten & LRC-Editor-Buttons aktivieren
	m_bRepeatOnceUsed = false;

	PlayMp3(audioPath);
	UpdateLrcEditorButtonStates();
}


void CLyricsPlayerDlg::LoadLrcFile(const CString& lrcFilePath) {
	m_lyrics.clear();
	m_bManualLrcEdit = false;

	std::ifstream inFile(lrcFilePath.GetString(), std::ios::binary);
	if (!inFile.is_open()) {
		m_listLyrics.ResetContent();
		m_listLyrics.Invalidate(TRUE);
		return;
	}

	std::string rawContent((std::istreambuf_iterator<char>(inFile)),
		std::istreambuf_iterator<char>());
	inFile.close();

	if (rawContent.empty()) {
		m_listLyrics.ResetContent();
		m_listLyrics.Invalidate(TRUE);
		return;
	}

	// 1. Encoding erkennen (UTF-8 mit/ohne BOM vs. Windows-1252) & in CString umwandeln
	CString wideContent;
	if (rawContent.size() >= 3 &&
		static_cast<unsigned char>(rawContent[0]) == 0xEF &&
		static_cast<unsigned char>(rawContent[1]) == 0xBB &&
		static_cast<unsigned char>(rawContent[2]) == 0xBF) {
		wideContent = FromUtf8(rawContent.substr(3).c_str());
	}
	else {
		int wideLen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, rawContent.c_str(), -1, NULL, 0);
		if (wideLen > 0) {
			wideContent = FromUtf8(rawContent.c_str());
		}
		else {
			int ansiLen = MultiByteToWideChar(1252, 0, rawContent.c_str(), -1, NULL, 0);
			if (ansiLen > 0) {
				MultiByteToWideChar(1252, 0, rawContent.c_str(), -1, wideContent.GetBuffer(ansiLen), ansiLen);
				wideContent.ReleaseBuffer();
			}
		}
	}

	// 2. Zeilenweise parsen (garantiert ausbruchsicher über prevPos)
	int curPos = 0;
	while (curPos != -1 && curPos < wideContent.GetLength()) {
		int prevPos = curPos;
		CString line = wideContent.Tokenize(L"\r\n", curPos);
		if (curPos == prevPos) break;

		CString trimmed = line;
		trimmed.Trim();

		if (!trimmed.IsEmpty()) {
			// Metadaten-Tags wie [ar:...], [ti:...], [al:...], [by:...] überspringen
			bool isMetaTag = false;
			if (trimmed.GetLength() >= 5 && trimmed[0] == L'[') {
				int closeIdx = trimmed.Find(L']');
				if (closeIdx > 2 && closeIdx == trimmed.GetLength() - 1) {
					CString inside = trimmed.Mid(1, closeIdx - 1);
					int colonIdx = inside.Find(L':');
					bool startsWithDigit = (inside[0] >= L'0' && inside[0] <= L'9');
					if (colonIdx > 0 && !startsWithDigit) {
						isMetaTag = true;
					}
				}
			}

			if (!isMetaTag) {
				std::vector<long> lineTimestamps;
				CString rest = trimmed;

				// Alle führenden Zeitstempel [mm:ss.xx] oder [mm:ss.xxx] auslesen
				while (rest.GetLength() >= 7 && rest[0] == L'[') {
					int closePos = rest.Find(L']');
					if (closePos < 4 || closePos > 12) break;

					CString tagContent = rest.Mid(1, closePos - 1);
					int colonPos = tagContent.Find(L':');
					bool startsWithDigit = (tagContent[0] >= L'0' && tagContent[0] <= L'9');
					if (colonPos <= 0 || !startsWithDigit) break;

					int minutes = _wtoi(tagContent.Left(colonPos));
					double seconds = _wtof(tagContent.Mid(colonPos + 1));
					long totalMs = static_cast<long>(minutes * 60000.0 + seconds * 1000.0 + 0.5);

					lineTimestamps.push_back(totalMs);
					rest = rest.Mid(closePos + 1);
					rest.TrimLeft();
				}

				if (!lineTimestamps.empty()) {
					for (size_t t = 0; t < lineTimestamps.size(); ++t) {
						decltype(m_lyrics)::value_type entry;
						entry.timeMs = lineTimestamps[t];
						entry.text = rest;
						m_lyrics.push_back(entry);
					}
				}
				else {
					// Reine Textzeile ohne Zeitstempel
					decltype(m_lyrics)::value_type entry;
					entry.timeMs = -1;
					entry.text = trimmed;
					m_lyrics.push_back(entry);
				}
			}
		}
	}

	// 3. Sortieren (nur wenn Zeitstempel vorhanden sind)
	bool hasAnyTimestamps = false;
	for (size_t i = 0; i < m_lyrics.size(); ++i) {
		if (m_lyrics[i].timeMs >= 0) {
			hasAnyTimestamps = true;
			break;
		}
	}
	if (hasAnyTimestamps) {
		std::stable_sort(m_lyrics.begin(), m_lyrics.end(),
			[](const decltype(m_lyrics)::value_type& a, const decltype(m_lyrics)::value_type& b) {
			if (a.timeMs < 0) return false;
			if (b.timeMs < 0) return true;
			return a.timeMs < b.timeMs;
		});
	}

	// 4. In die Lyrics-ListBox schreiben (inkl. [mm:ss.xx] wenn vorhanden)
	m_listLyrics.SetRedraw(FALSE);
	m_listLyrics.ResetContent();

	for (size_t i = 0; i < m_lyrics.size(); ++i) {
		if (m_lyrics[i].timeMs >= 0) {
			CString displayLine = FormatLrcTimestamp(m_lyrics[i].timeMs) + L" " + m_lyrics[i].text;
			m_listLyrics.AddString(displayLine);
		}
		else {
			m_listLyrics.AddString(m_lyrics[i].text);
		}
	}

	m_listLyrics.SetRedraw(TRUE);
	m_listLyrics.Invalidate(TRUE);
}


void CLyricsPlayerDlg::OnTimer(UINT_PTR nIDEvent) {
	if (nIDEvent == 5) {
		bool keepSpinning = (m_activeDownloadCount > 0) || (GetTickCount64() < m_spinnerMinEndTime);
		if (keepSpinning) {
			m_spinnerCurrentFrame = (m_spinnerCurrentFrame + 1) % 12;
			if (m_picSpinner.GetSafeHwnd()) {
				CRect rc;
				m_picSpinner.GetWindowRect(&rc);
				ScreenToClient(&rc);
				CClientDC dc(this);
				DrawSpinnerFrame(dc, rc);
			}
		}
		else {
			KillTimer(5); // Kein Reset von m_spinnerCurrentFrame
			if (m_picSpinner.GetSafeHwnd()) {
				CRect rc;
				m_picSpinner.GetWindowRect(&rc);
				ScreenToClient(&rc);
				CClientDC dc(this);
				DrawSpinnerFrame(dc, rc);
			}
		}
		return;
	}


	if (nIDEvent == 4) {
		m_marqueeOffsetX -= 2; // Geschwindigkeit: 2 Pixel pro Tick nach links

		if (m_picMarquee.GetSafeHwnd()) {
			CRect marqueeRect;
			m_picMarquee.GetWindowRect(&marqueeRect);
			ScreenToClient(&marqueeRect);

			CClientDC dc(this);
			DrawScrollingMarquee(dc, marqueeRect);
		}
		return;
	}

	if (nIDEvent == 3) {
		m_dodecaAngleX += 0.022;
		m_dodecaAngleY += 0.031;
		m_dodecaAngleZ += 0.014;

		if (m_picDodeca.GetSafeHwnd()) {
			CRect dodecaRect;
			m_picDodeca.GetWindowRect(&dodecaRect);
			ScreenToClient(&dodecaRect);

			CClientDC dc(this);
			DrawRotatingDodecahedron(dc, dodecaRect);
		}
		return;
	}

	// Timer 2: Verzögerter Start des Datenbank-Threads nach dem ersten Zeichnen des Fensters
	if (nIDEvent == 2) {
		KillTimer(2);
		LoadTreeFromDatabase();
		return;
	}

	// Timer 1: Laufende Wiedergabe (Position, Fortschritts-Slider, Live-Wellenform, Lyrics & Auto-Next)
	if (nIDEvent == 1) {
		if (!m_pMediaSession) {
			CDialogEx::OnTimer(nIDEvent);
			return;
		}

		// 1. Media Foundation Events abfragen (MESessionTopologySet & MESessionEnded)
		bool finished = false;
		IMFMediaEvent* pEvent = nullptr;
		while (SUCCEEDED(m_pMediaSession->GetEvent(MF_EVENT_FLAG_NO_WAIT, &pEvent))) {
			MediaEventType met = MEUnknown;
			pEvent->GetType(&met);
			pEvent->Release();

			if (met == MESessionTopologySet) {
				ApplyVolume(); // Lautstärke anwenden, sobald der Audio-Renderer verbunden ist
			}
			else if (met == MESessionEnded) {
				finished = true;
			}
		}

		if (finished && !m_isPaused) {
			KillTimer(1);

			CString modeStr = L"Normal";
			int modeIdx = m_cmbPlayMode.GetSafeHwnd() ? m_cmbPlayMode.GetCurSel() : CB_ERR;
			if (modeIdx != CB_ERR) {
				m_cmbPlayMode.GetLBText(modeIdx, modeStr);
			}

			// 1. "Repeat": Aktuelles Lied immer wieder von vorne abspielen
			if (modeStr.CompareNoCase(L"Repeat") == 0) {
				if (!m_currentMp3Path.IsEmpty()) {
					PlayMp3(m_currentMp3Path);
					return;
				}
			}
			// 2. "Repeat 1x": Aktuelles Lied einmal wiederholen, danach im Album fortfahren / stoppen
			else if (modeStr.CompareNoCase(L"Repeat 1x") == 0) {
				if (!m_bRepeatOnceUsed && !m_currentMp3Path.IsEmpty()) {
					m_bRepeatOnceUsed = true;
					PlayMp3(m_currentMp3Path);
					return;
				}
				m_bRepeatOnceUsed = false;
				if (m_hPlayingItem != NULL) {
					HTREEITEM hNextTrack = m_treeMusic.GetNextSiblingItem(m_hPlayingItem);
					if (hNextTrack != NULL) {
						m_treeMusic.EnsureVisible(hNextTrack);
						m_treeMusic.SelectItem(hNextTrack);
						return;
					}
				}
			}
			// 3. "Shuffle": Zufälligen Song aus der ganzen Bibliothek abspielen + TreeView-Selection mitführen
			else if (modeStr.CompareNoCase(L"Shuffle") == 0) {
				HTREEITEM hRandTrack = GetRandomTrackItemFromTree();
				if (hRandTrack != NULL) {
					HTREEITEM hAlb = m_treeMusic.GetParentItem(hRandTrack);
					HTREEITEM hArt = (hAlb != NULL) ? m_treeMusic.GetParentItem(hAlb) : NULL;
					if (hArt != NULL) m_treeMusic.Expand(hArt, TVE_EXPAND);
					if (hAlb != NULL) m_treeMusic.Expand(hAlb, TVE_EXPAND);

					m_treeMusic.EnsureVisible(hRandTrack);
					m_treeMusic.SelectItem(hRandTrack);
					return;
				}
			}
			// 4. "Normal" (Default): Nächstes Lied im aktuellen Album spielen, am Albumende stoppen
			else {
				if (m_hPlayingItem != NULL) {
					HTREEITEM hNextTrack = m_treeMusic.GetNextSiblingItem(m_hPlayingItem);
					if (hNextTrack != NULL) {
						m_treeMusic.EnsureVisible(hNextTrack);
						m_treeMusic.SelectItem(hNextTrack);
						return;
					}
				}
			}

			m_hPlayingItem = NULL;
			OnBnClickedBtnStop();
			return;
		}

		// 2. Aktuelle Wiedergabeposition aus der PresentationClock auslesen
		long currentPosMs = 0;
		IMFClock* pClock = nullptr;
		if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
			IMFPresentationClock* pPresClock = nullptr;
			if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
				MFTIME time100ns = 0;
				if (SUCCEEDED(pPresClock->GetTime(&time100ns))) {
					currentPosMs = static_cast<long>(time100ns / 10000);
				}
				pPresClock->Release();
			}
			pClock->Release();
		}

		// 3. Scrollendes Live-Band (Wellenform) direkt & flackerfrei zeichnen
		m_waveCurrentPosMs = currentPosMs;
		if (m_picWaveform.GetSafeHwnd()) {
			CRect waveRect;
			m_picWaveform.GetWindowRect(&waveRect);
			ScreenToClient(&waveRect);

			CClientDC dc(this);
			DrawScrollingWaveform(dc, waveRect);
		}

		// 4. Zeit-Anzeige aktualisieren
		CString timeText;
		timeText.Format(L"%s / %s", FormatTimeMs(currentPosMs), FormatTimeMs(m_totalLengthMs));
		m_editTime.SetWindowText(timeText);

		// 5. Fortschritts-Slider synchron mitführen (solange der Nutzer ihn nicht zieht)
		if (!m_isDraggingPos && m_totalLengthMs > 0) {
			int sliderPos = static_cast<int>((static_cast<long long>(currentPosMs) * 1000) / m_totalLengthMs);
			m_sliderPos.SetPos(sliderPos);
		}

		// 6. Lyrics synchronisieren (Zeilen ohne Zeitstempel überspringen)
		if (!m_lyrics.empty() && !m_bManualLrcEdit) {
			int activeIndex = -1;
			for (size_t i = 0; i < m_lyrics.size(); ++i) {
				if (m_lyrics[i].timeMs < 0) continue;

				if (currentPosMs >= m_lyrics[i].timeMs) {
					activeIndex = static_cast<int>(i);
				}
				else {
					break;
				}
			}

			if (activeIndex != -1 && m_listLyrics.GetCurSel() != activeIndex) {
				m_listLyrics.SetCurSel(activeIndex);
				m_listLyrics.Invalidate(FALSE);
			}
		}
	}

	CDialogEx::OnTimer(nIDEvent);
}





CString CLyricsPlayerDlg::DecodeId3TextFrame(const std::vector<unsigned char>& data) {
	if (data.size() <= 1) return L"";

	unsigned char encoding = data[0];
	const unsigned char* raw = &data[1];
	size_t len = data.size() - 1;

	// 0 = ISO-8859-1 (Latin-1 / Windows-1252)
	if (encoding == 0) {
		std::string str(reinterpret_cast<const char*>(raw), len);
		size_t nullPos = str.find('\0');
		if (nullPos != std::string::npos) str.resize(nullPos);

		int wlen = MultiByteToWideChar(1252, 0, str.c_str(), -1, NULL, 0);
		if (wlen <= 0) return L"";
		CString res;
		MultiByteToWideChar(1252, 0, str.c_str(), -1, res.GetBuffer(wlen), wlen);
		res.ReleaseBuffer();
		return res;
	}
	// 1 = UTF-16 mit BOM (Byte Order Mark) oder 2 = UTF-16BE ohne BOM
	else if (encoding == 1 || encoding == 2) {
		if (len < 2) return L"";
		bool isBigEndian = (encoding == 2);
		size_t offset = 0;

		if (encoding == 1) {
			if (raw[0] == 0xFF && raw[1] == 0xFE) {
				isBigEndian = false;
				offset = 2;
			}
			else if (raw[0] == 0xFE && raw[1] == 0xFF) {
				isBigEndian = true;
				offset = 2;
			}
		}

		std::wstring wstr;
		for (size_t i = offset; i + 1 < len; i += 2) {
			wchar_t ch = isBigEndian
				? static_cast<wchar_t>((raw[i] << 8) | raw[i + 1])
				: static_cast<wchar_t>(raw[i] | (raw[i + 1] << 8));
			if (ch == L'\0') break;
			wstr.push_back(ch);
		}
		return CString(wstr.c_str());
	}
	// 3 = UTF-8
	else if (encoding == 3) {
		std::string str(reinterpret_cast<const char*>(raw), len);
		size_t nullPos = str.find('\0');
		if (nullPos != std::string::npos) str.resize(nullPos);
		return FromUtf8(str.c_str());
	}

	return L"";
}




Mp3TagInfo CLyricsPlayerDlg::ReadId3Tags(const CString& mp3Path) {
	Mp3TagInfo info;
	std::ifstream file(mp3Path.GetString(), std::ios::binary);
	if (!file.is_open()) return info;

	// 1. Prüfen auf ID3v2 Header am Dateianfang (10 Bytes)
	unsigned char header[10] = { 0 };
	file.read(reinterpret_cast<char*>(header), 10);

	if (file.gcount() == 10 && header[0] == 'I' && header[1] == 'D' && header[2] == '3') {
		unsigned char versionMajor = header[3]; // 3 = ID3v2.3, 4 = ID3v2.4
		unsigned char flags = header[5];

		// Synchsafe Integer für die Gesamtgröße des ID3v2-Blocks
		size_t tagSize = ((header[6] & 0x7F) << 21) |
			((header[7] & 0x7F) << 14) |
			((header[8] & 0x7F) << 7) |
			(header[9] & 0x7F);

		size_t bytesRead = 0;

		// Falls ein Extended Header gesetzt ist (Bit 6 in flags), diesen überspringen
		if ((flags & 0x40) != 0 && tagSize >= 4) {
			unsigned char extSizeBuf[4] = { 0 };
			file.read(reinterpret_cast<char*>(extSizeBuf), 4);
			size_t extSize = (versionMajor == 4)
				? (((extSizeBuf[0] & 0x7F) << 21) | ((extSizeBuf[1] & 0x7F) << 14) | ((extSizeBuf[2] & 0x7F) << 7) | (extSizeBuf[3] & 0x7F))
				: ((static_cast<size_t>(extSizeBuf[0]) << 24) | (static_cast<size_t>(extSizeBuf[1]) << 16) | (static_cast<size_t>(extSizeBuf[2]) << 8) | static_cast<size_t>(extSizeBuf[3]));

			if (versionMajor == 4 && extSize >= 4) {
				file.seekg(extSize - 4, std::ios::cur);
				bytesRead += extSize;
			}
			else if (versionMajor == 3) {
				file.seekg(extSize, std::ios::cur);
				bytesRead += 4 + extSize;
			}
		}

		// Alle Frames innerhalb des ID3v2-Tags durchlaufen
		while (bytesRead + 10 <= tagSize && file.good()) {
			unsigned char frameHeader[10] = { 0 };
			file.read(reinterpret_cast<char*>(frameHeader), 10);
			if (file.gcount() < 10) break;
			bytesRead += 10;

			// Padding erreicht (Null-Bytes am Ende des Tag-Blocks)
			if (frameHeader[0] == 0) break;

			std::string frameId(reinterpret_cast<char*>(frameHeader), 4);

			// Frame-Größe: in v2.4 Synchsafe, in v2.3 regulärer 32-Bit Big-Endian Integer
			size_t frameSize = 0;
			if (versionMajor == 4) {
				frameSize = ((frameHeader[4] & 0x7F) << 21) |
					((frameHeader[5] & 0x7F) << 14) |
					((frameHeader[6] & 0x7F) << 7) |
					(frameHeader[7] & 0x7F);
			}
			else {
				frameSize = (static_cast<size_t>(frameHeader[4]) << 24) |
					(static_cast<size_t>(frameHeader[5]) << 16) |
					(static_cast<size_t>(frameHeader[6]) << 8) |
					static_cast<size_t>(frameHeader[7]);
			}

			if (frameSize == 0 || bytesRead + frameSize > tagSize) break;

			// Gewünschte Text-Frames & USLT (Lyrics) einlesen
			if (frameId == "TIT2" || frameId == "TPE1" || frameId == "TALB" ||
				frameId == "TYER" || frameId == "TDRC" || frameId == "TCON" ||
				frameId == "TRCK" || frameId == "TCOM" || frameId == "USLT" ||
				frameId == "APIC") {

				std::vector<unsigned char> frameData(frameSize);
				file.read(reinterpret_cast<char*>(frameData.data()), frameSize);

				if (frameId == "USLT") {
					if (info.lyrics.IsEmpty()) {
						info.lyrics = DecodeId3UsltFrame(frameData);
					}
				}
				else if (frameId == "APIC") {
					if (info.coverData.empty()) {
						info.coverData = DecodeId3ApicFrame(frameData);
					}
				}
				else {
					CString val = DecodeId3TextFrame(frameData);
					if (frameId == "TIT2") info.title = val;
					else if (frameId == "TPE1") info.artist = val;
					else if (frameId == "TALB") info.album = val;
					else if (frameId == "TYER" || frameId == "TDRC") {
						info.year = (val.GetLength() >= 4) ? val.Left(4) : val;
					}
					else if (frameId == "TCON") info.genre = val;
					else if (frameId == "TRCK") info.track = val;
					else if (frameId == "TCOM") info.composer = val;
				}
			}
			else {
				// Andere Frames (z. B. APIC-Cover) schnell überspringen
				file.seekg(frameSize, std::ios::cur);
			}
			bytesRead += frameSize;
		}
	}

	// 2. Fallback auf ID3v1 (letzte 128 Bytes der Datei), falls zentrale Felder noch leer sind
	if (info.title.IsEmpty() && info.artist.IsEmpty()) {
		file.clear();
		file.seekg(-128, std::ios::end);
		char v1[128] = { 0 };
		file.read(v1, 128);
		if (file.gcount() == 128 && strncmp(v1, "TAG", 3) == 0) {
			auto readV1Field = [](const char* src, int maxLen) -> CString {
				std::string s(src, maxLen);
				size_t end = s.find_last_not_of(" \0", std::string::npos, 2);
				if (end == std::string::npos) return L"";
				s.resize(end + 1);
				int wlen = MultiByteToWideChar(1252, 0, s.c_str(), -1, NULL, 0);
				CString res;
				MultiByteToWideChar(1252, 0, s.c_str(), -1, res.GetBuffer(wlen), wlen);
				res.ReleaseBuffer();
				return res;
			};

			info.title = readV1Field(v1 + 3, 30);
			info.artist = readV1Field(v1 + 33, 30);
			info.album = readV1Field(v1 + 63, 30);
			info.year = readV1Field(v1 + 93, 4);
			if (v1[125] == 0 && v1[126] != 0) {
				info.track.Format(L"%d", static_cast<unsigned char>(v1[126]));
			}
		}
	}

	return info;
}




void CLyricsPlayerDlg::LoadMp3Tags(const CString& mp3Path) {
	Mp3TagInfo tags = ReadAudioTags(mp3Path);

	// Falls Titel-Tag leer ist, Dateinamen als Fallback nutzen
	if (tags.title.IsEmpty()) {
		fs::path p(mp3Path.GetString());
		tags.title = p.stem().c_str();
	}

	m_editTitle.SetWindowText(tags.title);
	m_editArtist.SetWindowText(tags.artist);
	m_editAlbum.SetWindowText(tags.album);
	m_editYear.SetWindowText(tags.year);
	m_editGenre.SetWindowText(tags.genre);
	m_editTrack.SetWindowText(tags.track);
	m_editComposer.SetWindowText(tags.composer);
}




void CLyricsPlayerDlg::UpdateLayout() {
	if (!m_treeMusic.GetSafeHwnd() || !m_listLyrics.GetSafeHwnd()) return;

	CRect clientRect;
	GetClientRect(&clientRect);
	if (clientRect.Width() < 450 || clientRect.Height() < 300) return;

	const int margin = 10;
	const int splitterWidth = 6;
	const int gap = 4;

	int minTreeW = 180;
	int maxTreeW = clientRect.Width() - 360;
	if (maxTreeW < minTreeW) maxTreeW = minTreeW;

	int treeW = m_splitterX - margin - gap;
	if (treeW < minTreeW) treeW = minTreeW;
	if (treeW > maxTreeW) treeW = maxTreeW;
	m_splitterX = margin + treeW + gap;

	// 1. Linke Seite: Suchfeld, TreeView & Statistik-Box
	CRect searchRect;
	m_editSearch.GetWindowRect(&searchRect);
	ScreenToClient(&searchRect);
	int searchH = searchRect.Height();
	m_editSearch.MoveWindow(margin, margin, treeW, searchH);

	CRect statsRect;
	m_editStats.GetWindowRect(&statsRect);
	ScreenToClient(&statsRect);
	int statsH = statsRect.Height();
	int statsY = clientRect.Height() - margin - statsH;
	m_editStats.MoveWindow(margin, statsY, treeW, statsH);

	int treeY = margin + searchH + 6;
	int treeH = statsY - treeY - 6;
	if (treeH < 80) treeH = 80;
	m_treeMusic.MoveWindow(margin, treeY, treeW, treeH);

	// 2. Vertikale Splitter-Leiste
	m_splitterRect.SetRect(m_splitterX, margin, m_splitterX + splitterWidth, clientRect.Height() - margin);

	// 3. Rechte Seite: Controls, Wellenform, Lyrics-ListBox & untere LRC-Buttons + Font-Controls + Spinner
	int rightStartX = m_splitterX + splitterWidth + gap;

	int lrcBtnH = 26;
	if (m_btnSetTimestamp.GetSafeHwnd()) {
		CRect rBtn;
		m_btnSetTimestamp.GetWindowRect(&rBtn);
		if (rBtn.Height() > 0) lrcBtnH = rBtn.Height();
	}
	int lrcBtnY = clientRect.Height() - margin - lrcBtnH;

	for (auto& kv : m_initialRightRects) {
		UINT id = kv.first;
		CRect rc = kv.second;
		CWnd* pCtrl = GetDlgItem(id);
		if (pCtrl != nullptr && pCtrl->GetSafeHwnd()) {
			int newX = rightStartX + rc.left;
			int newY = rc.top;
			int newW = rc.Width();
			int newH = rc.Height();

			if (id == IDC_LIST_LYRICS) {
				newW = clientRect.Width() - newX - margin;
				newH = lrcBtnY - rc.top - 6; // Endet sauber 6 px oberhalb der unteren Leiste
				if (newW < 100) newW = 100;
				if (newH < 80)  newH = 80;
			}
			else if (id == IDC_STATIC_WAVEFORM || id == IDC_STATIC_MARQUEE) {
				newW = clientRect.Width() - newX - margin;
				if (newW < 100) newW = 100;
			}
			else if (id == IDC_BTN_SET_TIMESTAMP || id == IDC_BTN_SAVE_LRC || id == IDC_BTN_CLEAR_TIMESTAMPS) {
				newY = lrcBtnY;
			}
			else if (id == IDC_COMBO_LYRICS_FONT || id == IDC_COMBO_LYRICS_SIZE ||
				id == IDC_CHK_LYRICS_BOLD || id == IDC_CHK_LYRICS_ITALIC ||
				id == IDC_COMBO_PLAYMODE || id == IDC_SLIDER_WATERMARK_ALPHA) {
				newY = lrcBtnY + (lrcBtnH - newH) / 2;
			}

			else if (id == IDC_STATIC_SPINNER) {
				newW = 24;
				newH = 24;
				newY = lrcBtnY + (lrcBtnH - newH) / 2; // Vertikal mittig auf Höhe der LRC-Buttons
			}

			pCtrl->MoveWindow(newX, newY, newW, newH);
		}
	}

	Invalidate(FALSE);
}





BOOL CLyricsPlayerDlg::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message) {
	if (m_isScanning) {
		::SetCursor(AfxGetApp()->LoadStandardCursor(IDC_WAIT));
		return TRUE;
	}

	CPoint pt;
	GetCursorPos(&pt);
	ScreenToClient(&pt);

	if (m_isDraggingSplitter || m_splitterRect.PtInRect(pt)) {
		::SetCursor(AfxGetApp()->LoadStandardCursor(IDC_SIZEWE));
		return TRUE;
	}

	if (nHitTest == HTCLIENT && HasClickableCover() && m_picCover.GetSafeHwnd()) {
		CRect coverRect;
		m_picCover.GetWindowRect(&coverRect);
		ScreenToClient(&coverRect);

		if (coverRect.PtInRect(pt)) {
			::SetCursor(::LoadCursor(NULL, IDC_HAND));
			return TRUE;
		}
	}

	return CDialogEx::OnSetCursor(pWnd, nHitTest, message);
}




bool CLyricsPlayerDlg::HasClickableCover() const {
	if (m_currentCoverPath.IsEmpty() || m_currentCoverPath == L"NONE") return false;
	if (m_currentCoverPath == L"APIC") return (m_pEmbeddedCover != nullptr);
	return true;
}


/*
void CLyricsPlayerDlg::OnLButtonUp(UINT nFlags, CPoint point) {
	if (HasClickableCover() && m_picCover.GetSafeHwnd()) {
		CRect coverRect;
		m_picCover.GetWindowRect(&coverRect);
		ScreenToClient(&coverRect);

		if (coverRect.PtInRect(point)) {
			Gdiplus::Image* pFullImg = nullptr;
			bool mustDeleteImg = false;

			if (m_currentCoverPath == L"APIC" && m_pEmbeddedCover != nullptr) {
				pFullImg = m_pEmbeddedCover;
			}
			else if (!m_currentCoverPath.IsEmpty() && m_currentCoverPath != L"NONE") {
#ifdef _DEBUG
#undef new
#endif
				pFullImg = Gdiplus::Image::FromFile(m_currentCoverPath);
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
				mustDeleteImg = true;
			}

			if (pFullImg != nullptr && pFullImg->GetLastStatus() == Gdiplus::Ok) {
				CCoverPreviewDlg previewDlg(pFullImg);
				previewDlg.ShowModalCentered(this);
			}

			if (mustDeleteImg && pFullImg != nullptr) {
				delete pFullImg;
			}
			return;
		}
	}

	CDialogEx::OnLButtonUp(nFlags, point);
}*/




void CLyricsPlayerDlg::OnLButtonDown(UINT nFlags, CPoint point) {
	if (m_splitterRect.PtInRect(point)) {
		m_isDraggingSplitter = true;
		SetCapture();
		DrawSplitterTrackLine(m_splitterX); // Erste Vorschau-Linie zeichnen
	}
	CDialogEx::OnLButtonDown(nFlags, point);
}

void CLyricsPlayerDlg::OnMouseMove(UINT nFlags, CPoint point) {
	if (m_isDraggingSplitter) {
		CRect clientRect;
		GetClientRect(&clientRect);

		int newX = point.x;
		if (newX < 190) newX = 190;
		if (newX > clientRect.Width() - 350) newX = clientRect.Width() - 350;

		if (newX != m_splitterX) {
			DrawSplitterTrackLine(m_splitterX); // Alte Linie entfernen
			m_splitterX = newX;
			DrawSplitterTrackLine(m_splitterX); // Neue Linie zeichnen
		}
	}
	CDialogEx::OnMouseMove(nFlags, point);
}





void CLyricsPlayerDlg::OnLButtonUp(UINT nFlags, CPoint point) {
	if (m_isDraggingSplitter) {
		DrawSplitterTrackLine(m_splitterX); // Vorschau-Linie entfernen
		m_isDraggingSplitter = false;
		ReleaseCapture();

		UpdateLayout(); // Controls EINMALIG sauber auf die neue Position setzen
		RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
		return;
	}

	if (HasClickableCover() && m_picCover.GetSafeHwnd()) {
		CRect coverRect;
		m_picCover.GetWindowRect(&coverRect);
		ScreenToClient(&coverRect);

		if (coverRect.PtInRect(point)) {
			Gdiplus::Image* pFullImg = nullptr;
			bool mustDeleteImg = false;

			if (m_currentCoverPath == L"APIC" && m_pEmbeddedCover != nullptr) {
				pFullImg = m_pEmbeddedCover;
			}
			else if (!m_currentCoverPath.IsEmpty() && m_currentCoverPath != L"NONE") {
#ifdef _DEBUG
#undef new
#endif
				pFullImg = Gdiplus::Image::FromFile(m_currentCoverPath);
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
				mustDeleteImg = true;
			}

			if (pFullImg != nullptr && pFullImg->GetLastStatus() == Gdiplus::Ok) {
				CCoverPreviewDlg previewDlg(pFullImg);
				previewDlg.ShowModalCentered(this);
			}

			if (mustDeleteImg && pFullImg != nullptr) {
				delete pFullImg;
			}
			return;
		}
	}

	CDialogEx::OnLButtonUp(nFlags, point);
}






void CLyricsPlayerDlg::DrawSplitterTrackLine(int x) {
	CClientDC dc(this);
	CRect clientRect;
	GetClientRect(&clientRect);

	// Invertiert eine 4 Pixel breite Linie (zweimaliger Aufruf löscht sie wieder spurlos)
	CRect trackRect(x, 10, x + 4, clientRect.Height() - 10);
	dc.InvertRect(&trackRect);
}


void CLyricsPlayerDlg::LoadSettings() {
	m_sliderVol.SetPos(m_volume);

	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) != SQLITE_OK) return;

	const char* sql = "SELECT Key, Value FROM Settings;";
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
		while (sqlite3_step(stmt) == SQLITE_ROW) {
			const char* key = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
			if (!key) continue;

			int val = sqlite3_column_int(stmt, 1);
			if (strcmp(key, "SplitterX") == 0 && val >= 190) {
				m_splitterX = val;
			}
			else if (strcmp(key, "Volume") == 0 && val >= 0 && val <= 1000) {
				m_volume = val;
			}
		}
		sqlite3_finalize(stmt);
	}
	sqlite3_close(db);
}





void CLyricsPlayerDlg::SaveSettings() {
	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) != SQLITE_OK) return;

	const char* sql = "INSERT OR REPLACE INTO Settings (Key, Value) VALUES (?, ?);";
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
		sqlite3_bind_text(stmt, 1, "SplitterX", -1, SQLITE_STATIC);
		sqlite3_bind_int(stmt, 2, m_splitterX);
		sqlite3_step(stmt);
		sqlite3_reset(stmt);

		sqlite3_bind_text(stmt, 1, "Volume", -1, SQLITE_STATIC);
		sqlite3_bind_int(stmt, 2, m_volume);
		sqlite3_step(stmt);

		auto saveSetting = [&](const char* keyName, int value) {
			sqlite3_reset(stmt);
			sqlite3_bind_text(stmt, 1, keyName, -1, SQLITE_STATIC);
			sqlite3_bind_int(stmt, 2, value);
			sqlite3_step(stmt);
		};

		saveSetting("UseItunes", (m_chkItunes.GetCheck() == BST_CHECKED) ? 1 : 0);
		saveSetting("UseMusicBrainz", (m_chkMusicBrainz.GetCheck() == BST_CHECKED) ? 1 : 0);
		saveSetting("UseDeezer", (m_chkDeezer.GetCheck() == BST_CHECKED) ? 1 : 0);
		saveSetting("UseLrcGet", (m_chkLrcGet.GetCheck() == BST_CHECKED) ? 1 : 0);


		sqlite3_finalize(stmt);
	}
	sqlite3_close(db);
}




void CLyricsPlayerDlg::ApplyVolume() {
	// Prozentwert im Edit-Feld aktualisieren (m_volume läuft von 0 bis 1000 -> / 10 = 0..100%)
	if (m_editVolume.GetSafeHwnd()) {
		int percent = m_volume / 10;
		if (percent < 0) percent = 0;
		if (percent > 100) percent = 100;

		CString volText;
		volText.Format(L"%d%%", percent);
		m_editVolume.SetWindowText(volText);
	}

	if (!m_pMediaSession) return;

	IMFSimpleAudioVolume* pVol = nullptr;
	if (SUCCEEDED(MFGetService(m_pMediaSession, MR_POLICY_VOLUME_SERVICE, IID_PPV_ARGS(&pVol)))) {
		float level = static_cast<float>(m_volume) / 1000.0f;
		if (level < 0.0f) level = 0.0f;
		if (level > 1.0f) level = 1.0f;
		pVol->SetMasterVolume(level);
		pVol->Release();
	}
}






void CLyricsPlayerDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
	if (pScrollBar != nullptr && pScrollBar->GetDlgCtrlID() == IDC_SLIDER_POS) {
		if (nSBCode == SB_THUMBTRACK) {
			m_isDraggingPos = true;
		}
		else if (nSBCode == SB_THUMBPOSITION || nSBCode == SB_ENDSCROLL) {
			if (m_pMediaSession && m_totalLengthMs > 0) {
				int sliderPos = m_sliderPos.GetPos();
				long targetMs = static_cast<long>((static_cast<long long>(sliderPos) * m_totalLengthMs) / 1000);

				PROPVARIANT varPos;
				PropVariantInit(&varPos);
				varPos.vt = VT_I8;
				varPos.hVal.QuadPart = static_cast<LONGLONG>(targetMs) * 10000;
				m_pMediaSession->Start(&GUID_NULL, &varPos);
				PropVariantClear(&varPos);
				m_isPaused = false;
			}
			m_isDraggingPos = false;
		}
	}
	else if (pScrollBar != nullptr && pScrollBar->GetDlgCtrlID() == IDC_SLIDER_WATERMARK_ALPHA) {
		int pos = m_sliderWatermarkAlpha.GetPos(); // 0 .. 255
		m_watermarkAlpha = static_cast<float>(pos) / 255.0f;
		m_listLyrics.SetWatermarkAlpha(m_watermarkAlpha); // Sofort sichtbar

		if (nSBCode == TB_ENDTRACK || nSBCode == SB_ENDSCROLL) {
			SaveIniAppearanceSettings(); // Wert in LyricsPlayer.ini speichern
		}
	}

	CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}




void CLyricsPlayerDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
	if (pScrollBar != nullptr && pScrollBar->GetDlgCtrlID() == IDC_SLIDER_VOL) {
		// Bei vertikalem Slider ist oben = 0 und unten = 1000 -> umkehren, damit oben = laut ist
		m_volume = 1000 - m_sliderVol.GetPos();
		ApplyVolume();
	}
	CDialogEx::OnVScroll(nSBCode, nPos, pScrollBar);
}



void CLyricsPlayerDlg::PrepareTreeForLiveLoad() {
	FreeTreeData(m_treeMusic.GetRootItem());
	m_treeMusic.DeleteAllItems();
	m_hLastSearchMatch = NULL;
	m_hPlayingItem = NULL;

	m_liveLastArtist.Empty();
	m_liveLastAlbum.Empty();
	m_hLiveArtist = NULL;
	m_hLiveAlbum = NULL;

	while (m_imageList.GetImageCount() > 0) {
		m_imageList.Remove(0);
	}

	// Index 0: vinyl.ico (Interpreten) in 32x32
	HICON hVinylIcon = static_cast<HICON>(LoadImage(
		AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_VINYL), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
	if (hVinylIcon != NULL) {
		m_imageList.Add(hVinylIcon);
		DestroyIcon(hVinylIcon);
	}

	// Index 1: note.ico (Musikdateien) in 32x32
	HICON hNoteIcon = static_cast<HICON>(LoadImage(
		AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_NOTE), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
	if (hNoteIcon != NULL) {
		m_imageList.Add(hNoteIcon);
		DestroyIcon(hNoteIcon);
	}

	// Index 2: quest.ico (Fallback-Cover) in 32x32
	HICON hQuestIcon = static_cast<HICON>(LoadImage(
		AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_ICON_QUEST), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
	if (hQuestIcon != NULL) {
		m_imageList.Add(hQuestIcon);
		DestroyIcon(hQuestIcon);
	}

}




UINT AFX_CDECL CLyricsPlayerDlg::ScanAndLoadThreadProc(LPVOID pParam) {
	auto* pParams = reinterpret_cast<std::pair<CLyricsPlayerDlg*, CString*>*>(pParam);
	CLyricsPlayerDlg* pDlg = pParams->first;
	CString rootPath = *(pParams->second);
	delete pParams->second;
	delete pParams;

	fs::path root(rootPath.GetString());
	std::vector<fs::path> foundFiles;

	// 1. Ordner nach MP3-, FLAC-, OGG- und M4A-Dateien durchsuchen (VS 2015 kompatibel)
	std::error_code ec;
	if (fs::exists(root, ec) && fs::is_directory(root, ec)) {
		fs::recursive_directory_iterator it(root, ec);
		fs::recursive_directory_iterator endIt;

		while (it != endIt && !pDlg->m_bCancelThread) {
			if (!ec && fs::is_regular_file(it->path(), ec)) {
				std::wstring ext = it->path().extension().wstring();
				std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
				if (ext == L".mp3" || ext == L".flac" || ext == L".ogg" || ext == L".m4a") {
					foundFiles.push_back(it->path());
					if (foundFiles.size() % 10 == 0) {
						pDlg->PostMessage(WM_USER_SCAN_PROGRESS, static_cast<WPARAM>(foundFiles.size()), 0);
					}
				}
			}
			it.increment(ec);
			if (ec) {
				ec.clear(); // Geschützte Systemordner (z. B. $RECYCLE.BIN) überspringen
			}
		}
	}

	if (foundFiles.empty() || pDlg->m_bCancelThread) {
		pDlg->PostMessage(WM_USER_SCAN_FINISHED, 0, 0);
		return 0;
	}

	// 2. Gefundene Audiodateien in die SQLite-Datenbank schreiben
	sqlite3* db = nullptr;
	if (sqlite3_open(pDlg->m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		sqlite3_exec(db, "BEGIN TRANSACTION;", NULL, NULL, NULL);
		const char* insertSql = "INSERT OR IGNORE INTO Tracks (Artist, Album, Title, FilePath) VALUES (?, ?, ?, ?);";
		sqlite3_stmt* stmt = nullptr;

		if (sqlite3_prepare_v2(db, insertSql, -1, &stmt, NULL) == SQLITE_OK) {
			int total = static_cast<int>(foundFiles.size());

			// Negatives total signalisiert OnScanProgress: Nur Dateien in DB schreiben
			pDlg->PostMessage(WM_USER_SCAN_PROGRESS, 0, static_cast<LPARAM>(-total));

			for (int i = 0; i < total; ++i) {
				if (pDlg->m_bCancelThread) break;

				const fs::path& trackPath = foundFiles[i];
				CString fullPath = trackPath.c_str();

				// Echte Metadaten (ID3 / FLAC / OGG / M4A) auslesen
				Mp3TagInfo tags = pDlg->ReadAudioTags(fullPath);

				CString artist = tags.artist;
				CString album = tags.album;
				CString title = tags.title;

				artist.Trim();
				album.Trim();
				title.Trim();

				// Keine Ordnernamen mehr als Interpret oder Album verwenden
				if (artist.IsEmpty()) artist = L"Unbekannter Interpret";
				if (album.IsEmpty())  album = L"Unbekanntes Album";

				// Fallback für den Songtitel auf den bereinigten Dateinamen
				if (title.IsEmpty()) {
					std::wstring stemName = trackPath.stem().wstring();
					stemName = std::regex_replace(stemName, std::wregex(L"^\\d+\\s*[-._]?\\s*"), L"");
					title = stemName.c_str();
					title.Trim();
				}

				std::string uArtist = pDlg->ToUtf8(artist);
				std::string uAlbum = pDlg->ToUtf8(album);
				std::string uTitle = pDlg->ToUtf8(title);
				std::string uPath = pDlg->ToUtf8(fullPath);

				sqlite3_bind_text(stmt, 1, uArtist.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(stmt, 2, uAlbum.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(stmt, 3, uTitle.c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(stmt, 4, uPath.c_str(), -1, SQLITE_TRANSIENT);

				sqlite3_step(stmt);
				sqlite3_reset(stmt);

				if (i % 10 == 0 || i == total - 1) {
					pDlg->PostMessage(WM_USER_SCAN_PROGRESS, static_cast<WPARAM>(i + 1), static_cast<LPARAM>(total));
				}
			}
			sqlite3_finalize(stmt);
		}
		sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
		sqlite3_close(db);
	}

	// 3. Direkt im Anschluss aus der DB ins TreeView laden
	return LoadOnlyThreadProc(pDlg);
}


UINT AFX_CDECL CLyricsPlayerDlg::LoadOnlyThreadProc(LPVOID pParam) {
	CLyricsPlayerDlg* pDlg = reinterpret_cast<CLyricsPlayerDlg*>(pParam);

	sqlite3* db = nullptr;
	if (sqlite3_open(pDlg->m_dbPathUtf8.c_str(), &db) != SQLITE_OK) {
		pDlg->PostMessage(WM_USER_SCAN_FINISHED, 0, 0);
		return 0;
	}

	int totalTracks = 0;
	sqlite3_stmt* countStmt = nullptr;
	if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM Tracks;", -1, &countStmt, NULL) == SQLITE_OK) {
		if (sqlite3_step(countStmt) == SQLITE_ROW) {
			totalTracks = sqlite3_column_int(countStmt, 0);
		}
		sqlite3_finalize(countStmt);
	}

	if (totalTracks == 0) {
		sqlite3_close(db);
		pDlg->PostMessage(WM_USER_SCAN_FINISHED, 0, 0);
		return 0;
	}

	pDlg->PostMessage(WM_USER_SCAN_INIT, static_cast<WPARAM>(totalTracks), 1);

	const char* querySql = "SELECT Artist, Album, Title, FilePath FROM Tracks ORDER BY Artist COLLATE NOCASE ASC, Album COLLATE NOCASE ASC, Title COLLATE NOCASE ASC;";
	sqlite3_stmt* stmt = nullptr;

	if (sqlite3_prepare_v2(db, querySql, -1, &stmt, NULL) == SQLITE_OK) {
		int current = 0;
		CString lastThreadAlbumKey;
		bool currentAlbumHasCover = false;
		TrackBatchData* pBatch = new TrackBatchData();

		while (sqlite3_step(stmt) == SQLITE_ROW) {
			if (pDlg->m_bCancelThread) break;
			current++;

			TrackTransferData item;
			item.artist = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
			item.album = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
			item.title = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
			item.filePath = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
			item.currentIndex = current;
			item.totalCount = totalTracks;

			// Eindeutiger Schlüssel aus Artist + Album (wie im TreeView)
			CString albumKey = item.artist + L"|" + item.album;
			if (albumKey != lastThreadAlbumKey) {
				lastThreadAlbumKey = albumKey;
				currentAlbumHasCover = false;
			}

			// Solange für dieses Album noch kein Cover gefunden wurde, versuchen eines zu laden
			if (!currentAlbumHasCover) {
				item.hCoverBmp = CreateScaledCoverBitmap(item.filePath);
				if (item.hCoverBmp != NULL) {
					currentAlbumHasCover = true;
				}
			}

			pBatch->tracks.push_back(item);

			if (pBatch->tracks.size() >= 15) {
				pDlg->m_eventBatchDone.ResetEvent();
				pDlg->PostMessage(WM_USER_SCAN_TRACK, 0, reinterpret_cast<LPARAM>(pBatch));
				pBatch = new TrackBatchData();

				WaitForSingleObject(pDlg->m_eventBatchDone, 1000);
				Sleep(15);
			}
		}

		if (!pBatch->tracks.empty() && !pDlg->m_bCancelThread) {
			pDlg->m_eventBatchDone.ResetEvent();
			pDlg->PostMessage(WM_USER_SCAN_TRACK, 0, reinterpret_cast<LPARAM>(pBatch));
			WaitForSingleObject(pDlg->m_eventBatchDone, 1000);
		}
		else {
			for (size_t i = 0; i < pBatch->tracks.size(); ++i) {
				if (pBatch->tracks[i].hCoverBmp != NULL) DeleteObject(pBatch->tracks[i].hCoverBmp);
			}
			delete pBatch;
		}

		sqlite3_finalize(stmt);
	}


	sqlite3_close(db);
	pDlg->PostMessage(WM_USER_SCAN_FINISHED, 0, 0);
	return 0;
}






LRESULT CLyricsPlayerDlg::OnScanInit(WPARAM wParam, LPARAM lParam) {
	ClearTreeAndMemory();
	int total = static_cast<int>(wParam);

	PrepareTreeForLiveLoad();

	if (m_pScanDlg == nullptr) {
		m_pScanDlg = new CScanProgressDlg(this);
		m_pScanDlg->Create(IDD_SCAN_DIALOG, this);
		m_pScanDlg->SetAllowClose(true);  // Ab jetzt (beim Einlesen ins TreeView) wieder schließbar!
		m_pScanDlg->SetStatusText(L"Musikdatenbank wird eingelesen... (Sie können dieses Fenster schließen)");
		m_pScanDlg->CenterWindow(this);
		m_pScanDlg->ShowWindow(SW_SHOWNOACTIVATE); // Zeigt das Popup, ohne dem Hauptfenster den Fokus zu nehmen!
	}
	m_pScanDlg->SetTotalFiles(total);
	m_pScanDlg->ShowCancelButton(!m_isDbWriting);

	return 0;
}




LRESULT CLyricsPlayerDlg::OnScanTrack(WPARAM wParam, LPARAM lParam) {
	TrackBatchData* pBatch = reinterpret_cast<TrackBatchData*>(lParam);
	if (pBatch == nullptr) {
		m_eventBatchDone.SetEvent();
		return 0;
	}

	m_treeMusic.SetRedraw(FALSE);

	auto findChildByName = [&](HTREEITEM hParent, const CString& name) -> HTREEITEM {
		HTREEITEM hChild = (hParent == TVI_ROOT) ? m_treeMusic.GetRootItem() : m_treeMusic.GetChildItem(hParent);
		while (hChild != NULL) {
			if (m_treeMusic.GetItemText(hChild).CompareNoCase(name) == 0) {
				return hChild;
			}
			hChild = m_treeMusic.GetNextSiblingItem(hChild);
		}
		return NULL;
	};

	auto trackAlreadyInAlbum = [&](HTREEITEM hAlbumNode, const CString& title, const CString& filePath) -> bool {
		HTREEITEM hTrack = m_treeMusic.GetChildItem(hAlbumNode);
		while (hTrack != NULL) {
			CString* pExistingPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
			if (pExistingPath != nullptr && pExistingPath->CompareNoCase(filePath) == 0) {
				return true;
			}
			if (m_treeMusic.GetItemText(hTrack).CompareNoCase(title) == 0) {
				return true;
			}
			hTrack = m_treeMusic.GetNextSiblingItem(hTrack);
		}
		return false;
	};

	int lastCurrent = 0;
	int lastTotal = 0;

	for (size_t i = 0; i < pBatch->tracks.size(); ++i) {
		TrackTransferData& item = pBatch->tracks[i];
		item.artist.Trim();
		item.album.Trim();
		item.title.Trim();

		if (item.artist.IsEmpty()) item.artist = L"Unbekannter Interpret";
		if (item.album.IsEmpty())  item.album = L"Unbekanntes Album";
		if (item.title.IsEmpty())  item.title = L"Unbekannter Titel";

		lastCurrent = item.currentIndex;
		lastTotal = item.totalCount;

		// 1. Interpret suchen oder neu anlegen
		if (m_hLiveArtist == NULL || item.artist.CompareNoCase(m_liveLastArtist) != 0) {
			m_liveLastArtist = item.artist;
			m_hLiveArtist = findChildByName(TVI_ROOT, item.artist);
			if (m_hLiveArtist == NULL) {
				m_hLiveArtist = m_treeMusic.InsertItem(item.artist, 0, 0, TVI_ROOT);
			}
			m_hLiveAlbum = NULL;
			m_liveLastAlbum.Empty();
		}

		// 2. Album unter diesem Interpreten suchen oder neu anlegen
		if (m_hLiveAlbum == NULL || item.album.CompareNoCase(m_liveLastAlbum) != 0) {
			m_liveLastAlbum = item.album;
			m_hLiveAlbum = findChildByName(m_hLiveArtist, item.album);
			if (m_hLiveAlbum == NULL) {
				int coverIdx = 2;
				if (item.hCoverBmp != NULL) {
					int added = ImageList_Add(m_imageList.GetSafeHandle(), item.hCoverBmp, NULL);
					if (added != -1) coverIdx = added;
				}
				m_hLiveAlbum = m_treeMusic.InsertItem(item.album, coverIdx, coverIdx, m_hLiveArtist);
			}
			else if (item.hCoverBmp != NULL) {
				int curImg = 2, curSelImg = 2;
				m_treeMusic.GetItemImage(m_hLiveAlbum, curImg, curSelImg);
				if (curImg == 2) {
					int added = ImageList_Add(m_imageList.GetSafeHandle(), item.hCoverBmp, NULL);
					if (added != -1) {
						m_treeMusic.SetItemImage(m_hLiveAlbum, added, added);
					}
				}
			}
		}

		if (item.hCoverBmp != NULL) {
			DeleteObject(item.hCoverBmp);
			item.hCoverBmp = NULL;
		}

		// 3. Titel nur einfügen, wenn er in diesem Album noch nicht existiert
		if (!trackAlreadyInAlbum(m_hLiveAlbum, item.title, item.filePath)) {
			HTREEITEM hTrack = m_treeMusic.InsertItem(item.title, 1, 1, m_hLiveAlbum);
			CString* pPath = new CString(item.filePath);
			m_treeMusic.SetItemData(hTrack, reinterpret_cast<DWORD_PTR>(pPath));
		}
	}

	m_treeMusic.SetRedraw(TRUE);
	m_treeMusic.Invalidate(FALSE);

	// Zähler und ProgressBar im CScanProgressDlg aktualisieren
	if (m_pScanDlg != nullptr && lastTotal > 0) {
		m_pScanDlg->UpdateProgress(lastCurrent, lastTotal);
	}

	delete pBatch;
	m_eventBatchDone.SetEvent();
	return 0;
}



/*
LRESULT CLyricsPlayerDlg::OnScanTrack(WPARAM wParam, LPARAM lParam) {
	TrackBatchData* pBatch = reinterpret_cast<TrackBatchData*>(lParam);
	if (pBatch == nullptr) {
		m_eventBatchDone.SetEvent();
		return 0;
	}

	for (size_t i = 0; i < pBatch->tracks.size(); ++i) {
		const TrackTransferData& data = pBatch->tracks[i];

		CString cleanArtist = data.artist;
		CString cleanAlbum = data.album;
		CString cleanTitle = data.title;
		cleanArtist.Trim();
		cleanAlbum.Trim();
		cleanTitle.Trim();

		// 1. Interpret prüfen (ohne Groß-/Kleinschreibung -> verhindert doppelte Interpreten)
		if (cleanArtist.CompareNoCase(m_liveLastArtist) != 0) {
			m_hLiveArtist = m_treeMusic.InsertItem(cleanArtist, 0, 0);
			m_liveLastArtist = cleanArtist;
			m_liveLastAlbum.Empty();
			m_liveLastTitle.Empty();
		}

		// 2. Album prüfen (ohne Groß-/Kleinschreibung -> verhindert doppelte Alben)
		if (cleanAlbum.CompareNoCase(m_liveLastAlbum) != 0) {
			int coverIdx = 2; // Standard: Index 2 = quest.ico
			if (data.hCoverBmp != NULL) {
				int added = ImageList_Add(m_imageList.GetSafeHandle(), data.hCoverBmp, NULL);
				DeleteObject(data.hCoverBmp);
				if (added != -1) coverIdx = added;
			}

			m_hLiveAlbum = m_treeMusic.InsertItem(cleanAlbum, coverIdx, coverIdx, m_hLiveArtist);
			m_liveLastAlbum = cleanAlbum;
			m_liveLastTitle.Empty();
		}
		else if (data.hCoverBmp != NULL) {
			// Cover nachträglich setzen, falls es erst bei einem späteren Track des Albums gefunden wurde
			int added = ImageList_Add(m_imageList.GetSafeHandle(), data.hCoverBmp, NULL);
			DeleteObject(data.hCoverBmp);
			if (added != -1 && m_hLiveAlbum != NULL) {
				m_treeMusic.SetItemImage(m_hLiveAlbum, added, added);
			}
		}

		// 3. Doppelte Titel innerhalb desselben Albums verhindern (z. B. bei MP3 + FLAC Kopie)
		if (cleanTitle.CompareNoCase(m_liveLastTitle) == 0) {
			continue;
		}
		m_liveLastTitle = cleanTitle;

		HTREEITEM hTrack = m_treeMusic.InsertItem(cleanTitle, 1, 1, m_hLiveAlbum);
		CString* pFullPath = new CString(data.filePath);
		m_treeMusic.SetItemData(hTrack, reinterpret_cast<DWORD_PTR>(pFullPath));
	}

	m_treeMusic.UpdateWindow();

	if (!pBatch->tracks.empty() && m_pScanDlg != nullptr) {
		const TrackTransferData& last = pBatch->tracks.back();
		m_pScanDlg->SetStatusText(L"Lade Musikbibliothek...");
		m_pScanDlg->UpdateProgress(last.currentIndex, last.totalCount);
		m_pScanDlg->UpdateWindow();
	}

	delete pBatch;
	m_eventBatchDone.SetEvent();
	return 0;
}
*/



LRESULT CLyricsPlayerDlg::OnScanFinished(WPARAM wParam, LPARAM lParam) {
	if (m_pWorkerThread != nullptr) {
		m_pWorkerThread = nullptr;
	}

	if (m_pScanDlg != nullptr) {
		m_pScanDlg->DestroyWindow();
		delete m_pScanDlg;
		m_pScanDlg = nullptr;
	}

	m_isScanning = false;
	m_isDbWriting = false;


	EnableWindow(TRUE);
	EndWaitCursor();

	if (GetDlgItem(IDC_BTN_SCAN))       GetDlgItem(IDC_BTN_SCAN)->EnableWindow(TRUE);
	if (GetDlgItem(IDC_BTN_UPDATE_LIB)) GetDlgItem(IDC_BTN_UPDATE_LIB)->EnableWindow(TRUE);
	if (GetDlgItem(IDC_BTN_CLEAR_DB))	GetDlgItem(IDC_BTN_CLEAR_DB)->EnableWindow(TRUE);
	if (GetDlgItem(IDC_BTN_OPEN_DB))    GetDlgItem(IDC_BTN_OPEN_DB)->EnableWindow(TRUE);

	UpdateLibraryStats();

	// Nach Scan oder Bibliotheks-Update direkt zum aktuell laufenden Album springen
	if (!m_currentMp3Path.IsEmpty()) {
		HTREEITEM hArtist = m_treeMusic.GetRootItem();
		while (hArtist != NULL) {
			HTREEITEM hAlbum = m_treeMusic.GetChildItem(hArtist);
			while (hAlbum != NULL) {
				HTREEITEM hTrack = m_treeMusic.GetChildItem(hAlbum);
				while (hTrack != NULL) {
					CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
					if (pPath != nullptr && pPath->CompareNoCase(m_currentMp3Path) == 0) {
						m_hPlayingItem = hTrack;
						m_treeMusic.Expand(hArtist, TVE_EXPAND);
						m_treeMusic.Expand(hAlbum, TVE_EXPAND);
						m_treeMusic.EnsureVisible(hAlbum);
						m_treeMusic.SelectSetFirstVisible(hAlbum);
						return 0;
					}
					hTrack = m_treeMusic.GetNextSiblingItem(hTrack);
				}
				hAlbum = m_treeMusic.GetNextSiblingItem(hAlbum);
			}
			hArtist = m_treeMusic.GetNextSiblingItem(hArtist);
		}
	}

	return 0;
}




// Signatur in LyricsPlayerDlg.h anpassen:
// static HBITMAP CreateScaledCoverBitmap(const CString& mp3FilePath);
HBITMAP CLyricsPlayerDlg::CreateScaledCoverBitmap(const CString& audioFilePath) {
	fs::path p(audioFilePath.GetString());
	CString coverPath = CString(p.parent_path().c_str()) + L"\\cover.jpg";

	Gdiplus::Bitmap* pSrcImage = nullptr;
	std::error_code ec;

	// 1. Priorität: Lokale cover.jpg im Album-Ordner prüfen
	if (fs::exists(coverPath.GetString(), ec)) {
#ifdef _DEBUG
#undef new
#endif
		pSrcImage = new Gdiplus::Bitmap(coverPath);
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
		if (pSrcImage->GetLastStatus() != Gdiplus::Ok) {
			delete pSrcImage;
			pSrcImage = nullptr;
		}
	}

	// 2. Fallback: Eingebettetes Cover aus MP3, FLAC, OGG oder M4A laden
	if (pSrcImage == nullptr) {
		Mp3TagInfo tags = ReadAudioTags(audioFilePath);
		if (!tags.coverData.empty()) {
			pSrcImage = CreateBitmapFromMemory(tags.coverData);
		}
	}

	if (pSrcImage == nullptr) return NULL;

	// 3. Auf 32x32 Pixel für das TreeView skalieren
	Gdiplus::Bitmap scaledBmp(32, 32, PixelFormat32bppARGB);
	Gdiplus::Graphics graphics(&scaledBmp);
	graphics.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
	graphics.DrawImage(pSrcImage, 0, 0, 32, 32);

	delete pSrcImage;

	HBITMAP hBmp = NULL;
	scaledBmp.GetHBITMAP(Gdiplus::Color(0, 0, 0), &hBmp);
	return hBmp;
}






LRESULT CLyricsPlayerDlg::OnScanProgress(WPARAM wParam, LPARAM lParam) {
	int current = static_cast<int>(wParam);
	int total = static_cast<int>(lParam);

	if (m_pScanDlg != nullptr) {
		if (total == 0) {
			// Phase 1: Ordner werden noch nach MP3s durchsucht
			CString txt;
			txt.Format(L"Suche MP3/Flac/Ogg/m4a-Dateien... (%d gefunden)", current);
			m_pScanDlg->SetStatusText(txt);
		}
		else {
			bool isSimpleDbWrite = (total < 0);
			int realTotal = isSimpleDbWrite ? -total : total;

			m_pScanDlg->ShowCancelButton(isSimpleDbWrite);

			if (current == 0) {
				if (isSimpleDbWrite) {
					m_pScanDlg->SetStatusText(L"Schreibe Dateien in die Datenbank...");
				}
				else {	
					m_pScanDlg->SetStatusText(L"Aktualisiere Lyrics und Cover und die DB...");
				}
				m_pScanDlg->SetTotalFiles(realTotal);
			}
			else {
				m_pScanDlg->UpdateProgress(current, realTotal);
			}
		}
	}
	return 0;
}




CString CLyricsPlayerDlg::DecodeId3UsltFrame(const std::vector<unsigned char>& data) {
	// Mindestens 1 Byte Encoding + 3 Bytes Sprache + 1 Byte Terminator
	if (data.size() <= 5) return L"";

	unsigned char encoding = data[0];
	size_t pos = 4; // Encoding (1) + Language (3) überspringen

					// Inhaltsbeschreibung (Content Descriptor) bis zum Null-Terminator überspringen
	if (encoding == 1 || encoding == 2) {
		while (pos + 1 < data.size()) {
			if (data[pos] == 0 && data[pos + 1] == 0) {
				pos += 2;
				break;
			}
			pos += 2;
		}
	}
	else {
		while (pos < data.size()) {
			if (data[pos] == 0) {
				pos += 1;
				break;
			}
			pos += 1;
		}
	}

	if (pos >= data.size()) return L"";

	// Restliche Bytes mit dem bekannten Encoding-Byte an DecodeId3TextFrame übergeben
	std::vector<unsigned char> textPayload;
	textPayload.reserve(1 + (data.size() - pos));
	textPayload.push_back(encoding);
	textPayload.insert(textPayload.end(), data.begin() + pos, data.end());

	return DecodeId3TextFrame(textPayload);
}




std::vector<unsigned char> CLyricsPlayerDlg::DecodeId3ApicFrame(const std::vector<unsigned char>& data) {
	if (data.size() <= 6) return{};

	unsigned char encoding = data[0];
	size_t pos = 1;

	// 1. MIME-Type bis zum Null-Byte überspringen (immer ASCII / 1-Byte)
	while (pos < data.size() && data[pos] != 0) {
		pos++;
	}
	pos++; // Null-Byte überspringen

		   // 2. Picture-Type (1 Byte) überspringen
	if (pos >= data.size()) return{};
	pos += 1;

	// 3. Beschreibung (Description) bis zum Null-Terminator überspringen
	if (encoding == 1 || encoding == 2) {
		while (pos + 1 < data.size()) {
			if (data[pos] == 0 && data[pos + 1] == 0) {
				pos += 2;
				break;
			}
			pos += 2;
		}
	}
	else {
		while (pos < data.size()) {
			if (data[pos] == 0) {
				pos += 1;
				break;
			}
			pos += 1;
		}
	}

	if (pos >= data.size()) return{};

	// 4. Reine Bilddaten (JPEG / PNG) zurückgeben
	return std::vector<unsigned char>(data.begin() + pos, data.end());
}

Gdiplus::Bitmap* CLyricsPlayerDlg::CreateBitmapFromMemory(const std::vector<unsigned char>& imageData) {
	if (imageData.empty()) return nullptr;

	HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, imageData.size());
	if (!hMem) return nullptr;

	void* pMem = GlobalLock(hMem);
	if (pMem) {
		memcpy(pMem, imageData.data(), imageData.size());
		GlobalUnlock(hMem);
	}

	IStream* pStream = nullptr;
	if (FAILED(CreateStreamOnHGlobal(hMem, TRUE, &pStream))) {
		GlobalFree(hMem);
		return nullptr;
	}

	// GDI+ lädt JPEG/PNG direkt aus dem Speicher-Stream
	Gdiplus::Bitmap* pBmp = Gdiplus::Bitmap::FromStream(pStream);
	pStream->Release(); // Gibt durch TRUE auch hMem automatisch frei, sobald pBmp gelöscht wird

	if (pBmp && pBmp->GetLastStatus() != Gdiplus::Ok) {
		delete pBmp;
		return nullptr;
	}
	return pBmp;
}



void CLyricsPlayerDlg::LoadCoverForTrack(const CString& mp3Path) {
	if (m_pEmbeddedCover != nullptr) {
		delete m_pEmbeddedCover;
		m_pEmbeddedCover = nullptr;
	}

	auto redrawCoverOnly = [&]() {
		if (m_picCover.GetSafeHwnd()) {
			CRect coverRect;
			m_picCover.GetWindowRect(&coverRect);
			ScreenToClient(&coverRect);
			InvalidateRect(&coverRect, FALSE);
		}
	};

	fs::path p(mp3Path.GetString());
	CString albumFolder = p.parent_path().c_str();
	CString folderCover = albumFolder + L"\\cover.jpg";

	// 1. Lokale cover.jpg prüfen
	std::error_code ec;
	if (fs::exists(folderCover.GetString(), ec)) {
		m_currentCoverPath = folderCover;
		redrawCoverOnly();
		return;
	}

	// 2. Eingebettetes Cover aus der Audiodatei prüfen
	Mp3TagInfo tags = ReadAudioTags(mp3Path);
	if (!tags.coverData.empty()) {
		m_currentCoverPath = L"APIC";
		m_pEmbeddedCover = CreateBitmapFromMemory(tags.coverData);
		redrawCoverOnly();
		return;
	}

	// 3. Kein Cover vorhanden -> Standardbild anzeigen (ohne UI-Thread durch Online-Suche zu blockieren)
	m_currentCoverPath = L"NONE";
	redrawCoverOnly();
}



std::string CLyricsPlayerDlg::UrlEncodeUtf8(const CString& text) {
	std::string utf8 = ToUtf8(text);
	std::string encoded;
	char hexBuf[8] = { 0 };

	for (size_t i = 0; i < utf8.size(); ++i) {
		unsigned char c = static_cast<unsigned char>(utf8[i]);
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
			encoded.push_back(c);
		}
		else if (c == ' ') {
			encoded += "%20";
		}
		else {
			sprintf_s(hexBuf, "%%%02X", c);
			encoded += hexBuf;
		}
	}
	return encoded;
}




CString CLyricsPlayerDlg::ExtractJsonStringField(const std::string& json, const std::string& fieldName) {
	std::string key = "\"" + fieldName + "\"";
	size_t keyPos = json.find(key);
	if (keyPos == std::string::npos) return L"";

	size_t colonPos = json.find(':', keyPos + key.length());
	if (colonPos == std::string::npos) return L"";

	size_t valStart = colonPos + 1;
	while (valStart < json.size() && (json[valStart] == ' ' || json[valStart] == '\t' || json[valStart] == '\r' || json[valStart] == '\n')) {
		valStart++;
	}

	if (valStart >= json.size() || json[valStart] != '"') {
		return L"";
	}
	valStart++;

	std::string rawValue;
	for (size_t i = valStart; i < json.size(); ++i) {
		if (json[i] == '\\' && i + 1 < json.size()) {
			char next = json[i + 1];
			if (next == 'n') { rawValue.push_back('\n'); i++; }
			else if (next == 'r') { rawValue.push_back('\r'); i++; }
			else if (next == 't') { rawValue.push_back('\t'); i++; }
			else if (next == '"') { rawValue.push_back('"'); i++; }
			else if (next == '\\') { rawValue.push_back('\\'); i++; }
			else { rawValue.push_back(next); i++; }
		}
		else if (json[i] == '"') {
			break;
		}
		else {
			rawValue.push_back(json[i]);
		}
	}

	return FromUtf8(rawValue.c_str());
}





bool CLyricsPlayerDlg::DownloadLyricsFromLrcLib(const CString& mp3Path, const Mp3TagInfo& tags, long durationSec) {
	CString cleanArtist = CleanSearchTerm(tags.artist);
	CString cleanTitle = CleanSearchTerm(tags.title);
	CString cleanAlbum = CleanSearchTerm(tags.album);

	if (cleanArtist.IsEmpty() || cleanTitle.IsEmpty()) return false;

	CString host = L"lrclib.";
	host += L"net";

	CString bestSyncedLyrics;
	CString bestPlainLyrics;

	// 1. Stufe: Exakte Abfrage über /api/get
	std::string getQuery = "/api/get?artist_name=" + UrlEncodeUtf8(cleanArtist) +
		"&track_name=" + UrlEncodeUtf8(cleanTitle);
	if (!cleanAlbum.IsEmpty()) {
		getQuery += "&album_name=" + UrlEncodeUtf8(cleanAlbum);
	}
	if (durationSec > 0) {
		getQuery += "&duration=" + std::to_string(durationSec);
	}

	std::string responseGet = HttpGetFromHost(host, FromUtf8(getQuery.c_str()), true);
	if (!responseGet.empty()) {
		bestSyncedLyrics = ExtractJsonStringField(responseGet, "syncedLyrics");
		bestPlainLyrics = ExtractJsonStringField(responseGet, "plainLyrics");
	}

	// 2. Stufe: Falls /api/get noch keine Zeitstempel ("syncedLyrics") geliefert hat -> /api/search durchsuchen!
	if (bestSyncedLyrics.IsEmpty()) {
		std::string searchQuery = "/api/search?artist_name=" + UrlEncodeUtf8(cleanArtist) +
			"&track_name=" + UrlEncodeUtf8(cleanTitle);

		std::string responseSearch = HttpGetFromHost(host, FromUtf8(searchQuery.c_str()), true);
		if (!responseSearch.empty()) {
			// Alle Treffer im JSON-Array nacheinander nach "syncedLyrics" absuchen
			size_t searchPos = 0;
			while (true) {
				size_t foundKey = responseSearch.find("\"syncedLyrics\"", searchPos);
				if (foundKey == std::string::npos) break;

				std::string subJson = responseSearch.substr(foundKey);
				CString candidate = ExtractJsonStringField(subJson, "syncedLyrics");
				if (!candidate.IsEmpty()) {
					bestSyncedLyrics = candidate;
					break; // Treffer mit Zeitstempeln gefunden!
				}
				searchPos = foundKey + 14;
			}

			// Falls auch in der Suche keine Zeitstempel waren, zumindest plainLyrics sichern
			if (bestSyncedLyrics.IsEmpty() && bestPlainLyrics.IsEmpty()) {
				bestPlainLyrics = ExtractJsonStringField(responseSearch, "plainLyrics");
			}
		}
	}

	// Synchronisierte Lyrics (mit Zeitstempeln) immer bevorzugen
	CString finalLyrics = !bestSyncedLyrics.IsEmpty() ? bestSyncedLyrics : bestPlainLyrics;
	if (finalLyrics.IsEmpty()) return false;

	fs::path lrcPath(mp3Path.GetString());
	lrcPath.replace_extension(L".lrc");

	// Als UTF-8 .lrc-Datei neben der MP3 speichern
	std::ofstream outFile(lrcPath.c_str(), std::ios::binary);
	if (!outFile.is_open()) return false;

	std::string utf8Lyrics = ToUtf8(finalLyrics);
	outFile.write(utf8Lyrics.data(), utf8Lyrics.size());
	outFile.close();

	return true;
}






std::string CLyricsPlayerDlg::HttpGetString(const CString& url) {
	URL_COMPONENTS urlComp = { 0 };
	urlComp.dwStructSize = sizeof(urlComp);
	wchar_t hostName[256] = { 0 };
	wchar_t urlPath[4096] = { 0 };

	urlComp.lpszHostName = hostName;
	urlComp.dwHostNameLength = _countof(hostName);
	urlComp.lpszUrlPath = urlPath;
	urlComp.dwUrlPathLength = _countof(urlPath);

	if (!WinHttpCrackUrl(url, 0, 0, &urlComp)) return "";

	CString fullPath = urlPath;

//	fullPath += extraInfo;

	HINTERNET hSession = WinHttpOpen(L"LyricsPlayerMFC/1.0 (https://github.com)",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);
	if (!hSession) return "";

	// TLS 1.2 explizit aktivieren (wichtig für iTunes, Deezer & MusicBrainz unter VS 2015)
	DWORD secureProtocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
	WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &secureProtocols, sizeof(secureProtocols));

	// Automatische Redirects (z. B. Cover Art Archive -> archive.org) erlauben
	DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
	WinHttpSetOption(hSession, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy));

	HINTERNET hConnect = WinHttpConnect(hSession, hostName, urlComp.nPort, 0);
	if (!hConnect) {
		WinHttpCloseHandle(hSession);
		return "";
	}

	DWORD flags = (urlComp.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
	HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", fullPath, NULL,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
	if (!hRequest) {
		WinHttpCloseHandle(hConnect);
		WinHttpCloseHandle(hSession);
		return "";
	}

	std::string responseBody;
	if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
		WinHttpReceiveResponse(hRequest, NULL)) {

		DWORD statusCode = 0;
		DWORD statusSize = sizeof(statusCode);
		WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
			WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);

		if (statusCode == 200) {
			DWORD bytesAvailable = 0;
			while (WinHttpQueryDataAvailable(hRequest, &bytesAvailable) && bytesAvailable > 0) {
				std::vector<char> buffer(bytesAvailable + 1, 0);
				DWORD bytesRead = 0;
				if (WinHttpReadData(hRequest, buffer.data(), bytesAvailable, &bytesRead) && bytesRead > 0) {
					responseBody.append(buffer.data(), bytesRead);
				}
			}
		}
	}

	WinHttpCloseHandle(hRequest);
	WinHttpCloseHandle(hConnect);
	WinHttpCloseHandle(hSession);
	return responseBody;
}



bool CLyricsPlayerDlg::HttpDownloadToFile(const CString& imageUrl, const CString& targetFilePath) {
	URL_COMPONENTS urlComp = { 0 };
	urlComp.dwStructSize = sizeof(urlComp);
	wchar_t hostName[256] = { 0 };
	wchar_t urlPath[4096] = { 0 };
	urlComp.lpszHostName = hostName;
	urlComp.dwHostNameLength = _countof(hostName);
	urlComp.lpszUrlPath = urlPath;
	urlComp.dwUrlPathLength = _countof(urlPath);

	if (!WinHttpCrackUrl(imageUrl, 0, 0, &urlComp)) return false;

	bool isHttps = (urlComp.nScheme == INTERNET_SCHEME_HTTPS);
	std::string binaryData = HttpGetFromHost(hostName, urlPath, isHttps);

	fs::path p(targetFilePath.GetString());
	return SaveAsRealJpegAndFolderJpg(binaryData, p.parent_path().c_str());
}




// 1. iTunes Search API
bool CLyricsPlayerDlg::TryDownloadFromItunes(const CString& artist, const CString& album, const CString& targetJpgPath) {
	CString cleanArtist = CleanSearchTerm(artist);
	CString cleanAlbum = CleanSearchTerm(album);
	CString searchTerm = cleanArtist + L" " + cleanAlbum;
	CString encodedTerm = FromUtf8(UrlEncodeUtf8(searchTerm).c_str());

	CString host = L"itunes.";
	host += L"apple.com";
	CString path = L"/search?term=" + encodedTerm + L"&entity=album&country=DE&limit=1";

	std::string json = HttpGetFromHost(host, path, true);
	if (json.empty()) return false;

	CString artworkUrl = ExtractJsonStringField(json, "artworkUrl100");
	if (artworkUrl.IsEmpty()) return false;

	artworkUrl.Replace(L"100x100bb.jpg", L"600x600bb.jpg");
	return HttpDownloadToFile(artworkUrl, targetJpgPath);
}

// 2. MusicBrainz + Cover Art Archive
bool CLyricsPlayerDlg::TryDownloadFromMusicBrainz(const CString& artist, const CString& album, const CString& targetJpgPath) {
	CString cleanArtist = CleanSearchTerm(artist);
	CString cleanAlbum = CleanSearchTerm(album);

	CString luceneQuery = L"artist:\"" + cleanArtist + L"\" AND release:\"" + cleanAlbum + L"\"";
	CString encodedQuery = FromUtf8(UrlEncodeUtf8(luceneQuery).c_str());

	CString mbHost = L"musicbrainz.org";
	CString mbPath = L"/ws/2/release/?query=" + encodedQuery + L"&fmt=json&limit=1";

	std::string json = HttpGetFromHost(mbHost, mbPath, true);
	if (json.empty()) return false;

	size_t releasesPos = json.find("\"releases\"");
	if (releasesPos == std::string::npos) return false;

	std::string subJson = json.substr(releasesPos);
	CString mbid = ExtractJsonStringField(subJson, "id");
	if (mbid.IsEmpty()) return false;

	CString caaHost = L"coverartarchive.org";
	CString caaPath = L"/release/" + mbid + L"/front-500";

	std::string imgData = HttpGetFromHost(caaHost, caaPath, true);
	if (imgData.size() < 512) return false;

	
	fs::path p(targetJpgPath.GetString()); 
	return SaveAsRealJpegAndFolderJpg(imgData, p.parent_path().c_str());

	//std::ofstream outFile(targetJpgPath.GetString(), std::ios::binary);
	//if (!outFile.is_open()) return false;
	//outFile.write(imgData.data(), imgData.size());
	//outFile.close();
	//return true;
}

// 3. Deezer API
bool CLyricsPlayerDlg::TryDownloadFromDeezer(const CString& artist, const CString& album, const CString& targetJpgPath) {
	CString cleanArtist = CleanSearchTerm(artist);
	CString cleanAlbum = CleanSearchTerm(album);
	CString searchTerm = cleanArtist + L" " + cleanAlbum;
	CString encodedTerm = FromUtf8(UrlEncodeUtf8(searchTerm).c_str());

	CString host = L"api.";
	host += L"deezer.com";
	CString path = L"/search/album?q=" + encodedTerm + L"&limit=1";

	std::string json = HttpGetFromHost(host, path, true);
	if (json.empty()) return false;

	CString coverUrl = ExtractJsonStringField(json, "cover_big");
	if (coverUrl.IsEmpty()) {
		coverUrl = ExtractJsonStringField(json, "cover_medium");
	}
	if (coverUrl.IsEmpty()) return false;

	coverUrl.Replace(L"\\/", L"/");
	return HttpDownloadToFile(coverUrl, targetJpgPath);
}


// Hauptfunktion mit definierter Reihenfolge: 1. iTunes -> 2. MusicBrainz -> 3. Deezer
bool CLyricsPlayerDlg::DownloadCoverArt(const CString& albumFolderPath, const CString& artist, const CString& album,
	bool useItunes, bool useMusicBrainz, bool useDeezer, bool embedInFiles) {
	if (artist.IsEmpty() || album.IsEmpty()) return false;

	CString targetJpgPath = albumFolderPath + L"\\cover.jpg";
	CString folderJpgPath = albumFolderPath + L"\\Folder.jpg";
	bool success = false;

	if (useItunes && TryDownloadFromItunes(artist, album, targetJpgPath)) {
		success = true;
	}
	else if (useMusicBrainz && TryDownloadFromMusicBrainz(artist, album, targetJpgPath)) {
		success = true;
	}
	else if (useDeezer && TryDownloadFromDeezer(artist, album, targetJpgPath)) {
		success = true;
	}

	if (success) {
		std::error_code ec;
		if (fs::exists(targetJpgPath.GetString(), ec)) {
			fs::copy_file(targetJpgPath.GetString(), folderJpgPath.GetString(), fs::copy_options::overwrite_existing, ec);
		}

		if (embedInFiles) {
			EmbedCoverInAlbumMp3s(albumFolderPath, targetJpgPath);
		}
	}
	return success;
}


// Bestehende 3-Parameter-Version leitet weiter (ohne Einbetten)
bool CLyricsPlayerDlg::DownloadCoverArt(const CString& albumFolderPath, const CString& artist, const CString& album) {
	return DownloadCoverArt(albumFolderPath, artist, album,
		m_chkItunes.GetCheck() == BST_CHECKED,
		m_chkMusicBrainz.GetCheck() == BST_CHECKED,
		m_chkDeezer.GetCheck() == BST_CHECKED,
		false);
}


// Rechtsklick im TreeView abfangen
void CLyricsPlayerDlg::OnNMRclickTreeMusic(NMHDR *pNMHDR, LRESULT *pResult) {
	CPoint ptScreen;
	GetCursorPos(&ptScreen);

	CPoint ptTree = ptScreen;
	m_treeMusic.ScreenToClient(&ptTree);

	UINT flags = 0;
	HTREEITEM hHit = m_treeMusic.HitTest(ptTree, &flags);
	if (hHit != NULL) {
		m_treeMusic.SelectItem(hHit);
		m_hContextTreeItem = hHit;

		// Prüfen, ob ein Album-Knoten oder ein Titel-Knoten angeklickt wurde (nicht der Interpret ganz oben)
		HTREEITEM hParent = m_treeMusic.GetParentItem(hHit);
		if (hParent != NULL) {
			bool isAlbumNode = (m_treeMusic.GetItemData(hHit) == NULL);

			CMenu popupMenu;
			popupMenu.CreatePopupMenu();
			popupMenu.AppendMenu(MF_STRING, ID_MENU_LOAD_COVER, L"Cover laden");
			popupMenu.AppendMenu(MF_STRING, ID_MENU_DELETE_COVER, L"Cover löschen");
			popupMenu.AppendMenu(MF_SEPARATOR);
			popupMenu.AppendMenu(MF_STRING, ID_MENU_LOAD_LYRICS, L"Lyrics laden");
			popupMenu.AppendMenu(MF_SEPARATOR);
			popupMenu.AppendMenu(MF_STRING, ID_MENU_EMBED, L"Einbetten");

			if (isAlbumNode) {
				popupMenu.AppendMenu(MF_SEPARATOR);
				popupMenu.AppendMenu(MF_STRING, ID_MENU_CREATE_M3U, L"m3u erstellen");
			}
			else {
				// Nur wenn ein einzelnes Lied angeklickt wurde:
				popupMenu.AppendMenu(MF_SEPARATOR);
				popupMenu.AppendMenu(MF_STRING, ID_MENU_CREATE_PDF, L"PDF Erstellen");
				popupMenu.AppendMenu(MF_SEPARATOR);
				popupMenu.AppendMenu(MF_STRING, ID_MENU_DELETE_SONG, L"Audio Datei löschen");
			}


			popupMenu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, this);
		}

	}
	*pResult = 0;
}




/*
void CLyricsPlayerDlg::OnNMRclickTreeMusic(NMHDR *pNMHDR, LRESULT *pResult) {
	CPoint ptScreen;
	GetCursorPos(&ptScreen);

	CPoint ptTree = ptScreen;
	m_treeMusic.ScreenToClient(&ptTree);

	UINT flags = 0;
	HTREEITEM hHit = m_treeMusic.HitTest(ptTree, &flags);
	if (hHit != NULL) {
		m_treeMusic.SelectItem(hHit);
		m_hContextTreeItem = hHit;

		HTREEITEM hParent = m_treeMusic.GetParentItem(hHit);
		if (hParent != NULL) {
			bool isAlbumNode = (m_treeMusic.GetItemData(hHit) == NULL);

			CMenu popupMenu;
			popupMenu.CreatePopupMenu();
			popupMenu.AppendMenu(MF_STRING, ID_MENU_LOAD_COVER, L"Cover laden");
			popupMenu.AppendMenu(MF_STRING, ID_MENU_DELETE_COVER, L"Cover löschen");
			popupMenu.AppendMenu(MF_SEPARATOR);
			popupMenu.AppendMenu(MF_STRING, ID_MENU_LOAD_LYRICS, L"Lyrics laden");
			popupMenu.AppendMenu(MF_SEPARATOR);
			popupMenu.AppendMenu(MF_STRING, ID_MENU_EMBED, L"Einbetten");

			// Nur wenn direkt ein Album angeklickt wurde: "m3u erstellen" anhängen
			if (isAlbumNode) {
				popupMenu.AppendMenu(MF_SEPARATOR);
				popupMenu.AppendMenu(MF_STRING, ID_MENU_CREATE_M3U, L"m3u erstellen");
			}

			popupMenu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, ptScreen.x, ptScreen.y, this);
		}
	}
	*pResult = 0;
}
*/







// Rechtsklick auf dem Picture Control (oder restlichen Dialog) abfangen
/*void CLyricsPlayerDlg::OnContextMenu(CWnd* pWnd, CPoint point) {
    CRect coverRect;
    m_picCover.GetWindowRect(&coverRect);

    // Prüfen, ob der Rechtsklick innerhalb des Cover-Bereichs erfolgte
    if (coverRect.PtInRect(point)) {
        m_hContextTreeItem = m_hPlayingItem; // Bezieht sich auf den aktuell laufenden Song

		CMenu popupMenu;
		popupMenu.CreatePopupMenu();
		UINT flags = (!m_currentMp3Path.IsEmpty() || m_hPlayingItem != NULL) ? MF_STRING : (MF_STRING | MF_GRAYED);
		popupMenu.AppendMenu(flags, ID_MENU_LOAD_COVER, L"Cover laden");
		popupMenu.AppendMenu(flags, ID_MENU_DELETE_COVER, L"Cover löschen");
		popupMenu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);

    }
}
*/

void CLyricsPlayerDlg::OnDeleteCover() {
	CString albumFolderPath;
	HTREEITEM hAlbumNode = NULL;

	// 1. Fall: Aus dem TreeView (oder aktuellem Song) ermitteln
	HTREEITEM hTarget = (m_hContextTreeItem != NULL) ? m_hContextTreeItem : m_hPlayingItem;
	if (hTarget != NULL) {
		CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTarget));
		if (pTrackPath != nullptr) {
			// Knoten ist ein Song -> Elternknoten ist das Album
			fs::path p(pTrackPath->GetString());
			albumFolderPath = p.parent_path().c_str();
			hAlbumNode = m_treeMusic.GetParentItem(hTarget);
		}
		else if (m_treeMusic.GetParentItem(hTarget) != NULL) {
			// Knoten ist direkt ein Album -> Pfad vom ersten Kind-Song holen
			hAlbumNode = hTarget;
			HTREEITEM hFirstChild = m_treeMusic.GetChildItem(hAlbumNode);
			if (hFirstChild != NULL) {
				CString* pChildPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hFirstChild));
				if (pChildPath != nullptr) {
					fs::path p(pChildPath->GetString());
					albumFolderPath = p.parent_path().c_str();
				}
			}
		}
	}
	// 2. Fallback: Falls nur m_currentMp3Path bekannt ist
	else if (!m_currentMp3Path.IsEmpty()) {
		fs::path p(m_currentMp3Path.GetString());
		albumFolderPath = p.parent_path().c_str();
	}

	if (!albumFolderPath.IsEmpty()) {
		DeleteCoverForAlbumFolder(albumFolderPath, hAlbumNode);
	}
	m_hContextTreeItem = NULL;
}

void CLyricsPlayerDlg::DeleteCoverForAlbumFolder(const CString& albumFolderPath, HTREEITEM hAlbumNode) {

	// 1. cover.jpg von der Festplatte löschen, falls vorhanden
	CString coverFile = albumFolderPath + L"\\cover.jpg";
	CString folderFile = albumFolderPath + L"\\Folder.jpg";

	std::error_code ec;
	if (fs::exists(coverFile.GetString(), ec))  fs::remove(coverFile.GetString(), ec);
	if (fs::exists(folderFile.GetString(), ec)) fs::remove(folderFile.GetString(), ec);



	// 2. Im TreeView das Album-Icon auf Index 2 (IDI_ICON_QUEST) zurücksetzen
	if (hAlbumNode != NULL) {
		m_treeMusic.SetItemImage(hAlbumNode, 2, 2);
		m_treeMusic.Invalidate(FALSE);
	}

	// 3. Falls dieses Album gerade im Picture Control angezeigt wird -> auf IDI_ICON_QUEST umstellen
	if (!m_currentMp3Path.IsEmpty()) {
		fs::path curP(m_currentMp3Path.GetString());
		CString currentAlbumFolder = curP.parent_path().c_str();
		if (currentAlbumFolder.CompareNoCase(albumFolderPath) == 0) {
			if (m_pEmbeddedCover != nullptr) {
				delete m_pEmbeddedCover;
				m_pEmbeddedCover = nullptr;
			}
			m_currentCoverPath = L"NONE";
			Invalidate(FALSE);
		}
	}
	else {
		m_currentCoverPath = L"NONE";
		Invalidate(FALSE);
	}
}



bool CLyricsPlayerDlg::ResolveAlbumFromContext(CString& outAlbumFolder, CString& outArtist, CString& outAlbum, CString& outSampleMp3, HTREEITEM& outAlbumNode) {
	outAlbumNode = NULL;
	HTREEITEM hTarget = (m_hContextTreeItem != NULL) ? m_hContextTreeItem : m_hPlayingItem;

	if (hTarget != NULL) {
		CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTarget));
		if (pTrackPath != nullptr) {
			// Knoten ist ein Song
			outSampleMp3 = *pTrackPath;
			outAlbumNode = m_treeMusic.GetParentItem(hTarget);
		}
		else if (m_treeMusic.GetParentItem(hTarget) != NULL) {
			// Knoten ist direkt ein Album
			outAlbumNode = hTarget;
			HTREEITEM hFirstChild = m_treeMusic.GetChildItem(outAlbumNode);
			if (hFirstChild != NULL) {
				CString* pChildPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hFirstChild));
				if (pChildPath != nullptr) {
					outSampleMp3 = *pChildPath;
				}
			}
		}
	}
	else if (!m_currentMp3Path.IsEmpty()) {
		outSampleMp3 = m_currentMp3Path;
	}

	if (outSampleMp3.IsEmpty()) return false;

	fs::path p(outSampleMp3.GetString());
	outAlbumFolder = p.parent_path().c_str();

	// Artist & Album aus ID3-Tags oder Ordnernamen ermitteln
	Mp3TagInfo tags = ReadAudioTags(outSampleMp3);
	outArtist = !tags.artist.IsEmpty() ? tags.artist : CString(p.parent_path().parent_path().filename().c_str());
	outAlbum = !tags.album.IsEmpty() ? tags.album : CString(p.parent_path().filename().c_str());

	return !outAlbumFolder.IsEmpty();
}


bool CLyricsPlayerDlg::TryDownloadFromLrcLibCover(const CString& artist, const CString& album, const CString& targetJpgPath) {
	CString query;
	query.Format(L"https://lrclib.net",
		FromUtf8(UrlEncodeUtf8(artist).c_str()),
		FromUtf8(UrlEncodeUtf8(album).c_str()));

	std::string json = HttpGetString(query);
	if (json.empty()) return false;

	// Prüfen, ob in der LRCLIB-Antwort eine Bild-URL enthalten ist
	const char* possibleFields[] = { "coverUrl", "artworkUrl", "image", "cover" };
	for (int i = 0; i < 4; ++i) {
		CString imgUrl = ExtractJsonStringField(json, possibleFields[i]);
		if (!imgUrl.IsEmpty() && imgUrl.Left(4).CompareNoCase(L"http") == 0) {
			imgUrl.Replace(L"\\/", L"/");
			if (HttpDownloadToFile(imgUrl, targetJpgPath)) {
				return true;
			}
		}
	}
	return false;
}








struct LoadCoverResultData {
	CString albumFolder;
	CString artist;
	CString album;
	CString targetJpgPath;
	HTREEITEM hAlbumNode;
	HBITMAP hNewBmp;
	bool success;
};



// In LyricsPlayerDlg.cpp (direkt oberhalb von OnLoadCover):
struct LoadCoverThreadParams {
	CLyricsPlayerDlg* pDlg;
	CString albumFolder;
	CString artist;
	CString album;
	CString sampleMp3;
	HTREEITEM hAlbumNode;
	bool useItunes;
	bool useMusicBrainz;
	bool useDeezer;
	bool allCheckboxesUnchecked;
};

void CLyricsPlayerDlg::OnLoadCover() {
	CString albumFolder, artist, album, sampleMp3;
	HTREEITEM hAlbumNode = NULL;

	if (!ResolveAlbumFromContext(albumFolder, artist, album, sampleMp3, hAlbumNode)) {
		m_hContextTreeItem = NULL;
		return;
	}
	m_hContextTreeItem = NULL;

	// Erst NACH ResolveAlbumFromContext den gefüllten Ordnerpfad prüfen
	std::wstring folderKey = albumFolder.GetString();
	for (size_t i = 0; i < folderKey.size(); ++i) {
		if (folderKey[i] >= L'A' && folderKey[i] <= L'Z') folderKey[i] += 32;
	}
	{
		CSingleLock lock(&m_csCoverJobs, TRUE);
		if (!m_activeCoverJobs.insert(folderKey).second) {
			return; // Für genau dieses Album läuft bereits ein Cover-Download!
		}
	}

	bool bItunes = (m_chkItunes.GetCheck() == BST_CHECKED);
	bool bMusicBrainz = (m_chkMusicBrainz.GetCheck() == BST_CHECKED);
	bool bDeezer = (m_chkDeezer.GetCheck() == BST_CHECKED);

	LoadCoverThreadParams* pParams = new LoadCoverThreadParams();
	pParams->pDlg = this;
	pParams->albumFolder = albumFolder;
	pParams->artist = artist;
	pParams->album = album;
	pParams->sampleMp3 = sampleMp3;
	pParams->hAlbumNode = hAlbumNode;
	pParams->useItunes = bItunes;
	pParams->useMusicBrainz = bMusicBrainz;
	pParams->useDeezer = bDeezer;
	pParams->allCheckboxesUnchecked = (!bItunes && !bMusicBrainz && !bDeezer);

	NotifyDownloadStarted();
	AfxBeginThread(LoadCoverThreadProc, pParams);
}


UINT AFX_CDECL CLyricsPlayerDlg::LoadCoverThreadProc(LPVOID pParam) {
	LoadCoverThreadParams* pParams = reinterpret_cast<LoadCoverThreadParams*>(pParam);
	CLyricsPlayerDlg* pDlg = pParams->pDlg;

	CString targetJpgPath = pParams->albumFolder + L"\\cover.jpg";
	CString folderJpgPath = pParams->albumFolder + L"\\Folder.jpg";
	std::error_code ec;

	bool downloaded = pDlg->DownloadCoverArt(
		pParams->albumFolder,
		pParams->artist,
		pParams->album,
		pParams->useItunes,
		pParams->useMusicBrainz,
		pParams->useDeezer,
		false // Nicht in die Audiodateien einbetten
		);

	// Manueller Fallback, falls alle 3 Checkboxen deaktiviert sind (ebenfalls ohne Einbetten)
	if (!downloaded && pParams->allCheckboxesUnchecked) {
		if (pDlg->TryDownloadFromItunes(pParams->artist, pParams->album, targetJpgPath) ||
			pDlg->TryDownloadFromMusicBrainz(pParams->artist, pParams->album, targetJpgPath) ||
			pDlg->TryDownloadFromDeezer(pParams->artist, pParams->album, targetJpgPath)) {
			downloaded = true;
			if (fs::exists(targetJpgPath.GetString(), ec)) {
				fs::copy_file(targetJpgPath.GetString(), folderJpgPath.GetString(), fs::copy_options::overwrite_existing, ec);
			}
		}
	}

	LoadCoverResultData* pRes = new LoadCoverResultData();
	pRes->albumFolder = pParams->albumFolder;
	pRes->artist = pParams->artist;
	pRes->album = pParams->album;
	pRes->targetJpgPath = targetJpgPath;
	pRes->hAlbumNode = pParams->hAlbumNode;
	pRes->hNewBmp = NULL;
	pRes->success = (downloaded && fs::exists(targetJpgPath.GetString(), ec));

	if (pRes->success) {
		pRes->hNewBmp = CreateScaledCoverBitmap(pParams->sampleMp3);
	}

	// Laufenden Job für diesen Album-Ordner wieder freigeben
	std::wstring folderKey = pParams->albumFolder.GetString();
	for (size_t i = 0; i < folderKey.size(); ++i) {
		if (folderKey[i] >= L'A' && folderKey[i] <= L'Z') folderKey[i] += 32;
	}
	{
		CSingleLock lock(&pDlg->m_csCoverJobs, TRUE);
		pDlg->m_activeCoverJobs.erase(folderKey);
	}

	delete pParams;

	if (pDlg != nullptr && ::IsWindow(pDlg->GetSafeHwnd())) {
		pDlg->PostMessage(WM_USER_COVER_LOADED, 0, reinterpret_cast<LPARAM>(pRes));
	}
	else {
		if (pRes->hNewBmp != NULL) DeleteObject(pRes->hNewBmp);
		delete pRes;
	}

	return 0;
}




LRESULT CLyricsPlayerDlg::OnCoverLoaded(WPARAM wParam, LPARAM lParam) {


	LoadCoverResultData* pRes = reinterpret_cast<LoadCoverResultData*>(lParam);
	if (pRes == nullptr) return 0;

	if (pRes->success) {
		// 1. Thumbnail im TreeView-Albumknoten aktualisieren
		if (pRes->hAlbumNode != NULL && pRes->hNewBmp != NULL) {
			int newIdx = ImageList_Add(m_imageList.GetSafeHandle(), pRes->hNewBmp, NULL);
			if (newIdx != -1) {
				m_treeMusic.SetItemImage(pRes->hAlbumNode, newIdx, newIdx);
				m_treeMusic.Invalidate(FALSE);
			}
		}

		// 2. Großes Cover nur aktualisieren, wenn dieses Album aktuell ausgewählt/abgespielt wird
		bool isStillSelected = false;
		if (!m_currentMp3Path.IsEmpty()) {
			fs::path curFolder = fs::path(m_currentMp3Path.GetString()).parent_path();
			if (_wcsicmp(curFolder.c_str(), pRes->albumFolder.GetString()) == 0) {
				isStillSelected = true;
			}
		}
		HTREEITEM hSel = m_treeMusic.GetSelectedItem();
		if (hSel != NULL && (hSel == pRes->hAlbumNode || m_treeMusic.GetParentItem(hSel) == pRes->hAlbumNode)) {
			isStillSelected = true;
		}

		if (isStillSelected) {
			if (m_pEmbeddedCover != nullptr) {
				delete m_pEmbeddedCover;
				m_pEmbeddedCover = nullptr;
			}
			m_currentCoverPath = pRes->targetJpgPath;
			Invalidate(FALSE);
		}
	}
	else {
		AfxMessageBox(L"Kein Cover gefunden für:\nInterpret: " + CleanSearchTerm(pRes->artist) + L"\nAlbum: " + CleanSearchTerm(pRes->album));
	}

	if (pRes->hNewBmp != NULL) {
		DeleteObject(pRes->hNewBmp);
	}
	delete pRes;
	return 0;
}




CString CLyricsPlayerDlg::CleanSearchTerm(const CString& input) {
	std::wstring s(input.GetString());
	// Entfernt Zusätze in runden oder eckigen Klammern wie "(Deluxe)", "[CD1]", "(2006)"
	s = std::regex_replace(s, std::wregex(L"\\s*[\\(\\[][^\\)\\]]*[\\)\\]]"), L"");
	// Ersetzt Unterstriche durch Leerzeichen
	std::replace(s.begin(), s.end(), L'_', L' ');
	CString res(s.c_str());
	res.Trim();
	return res;
}






std::string CLyricsPlayerDlg::HttpGetFromHost(const CString& host, const CString& path, bool useHttps) {
	struct NetActivityGuard {
		HWND hWnd;
		NetActivityGuard(HWND h) : hWnd(h) {
			if (hWnd && ::IsWindow(hWnd)) ::PostMessage(hWnd, WM_USER_NET_ACTIVITY, 1, 0);
		}
		~NetActivityGuard() {
			if (hWnd && ::IsWindow(hWnd)) ::PostMessage(hWnd, WM_USER_NET_ACTIVITY, 0, 0);
		}
	} netGuard(GetSafeHwnd());

	HINTERNET hSession = WinHttpOpen(L"LyricsPlayerMFC/1.0 (https://github.com)",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);
	if (!hSession) return "";

	DWORD secureProtocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
	WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &secureProtocols, sizeof(secureProtocols));

	DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
	WinHttpSetOption(hSession, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy));

	INTERNET_PORT port = useHttps ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT;
	HINTERNET hConnect = WinHttpConnect(hSession, host, port, 0);
	if (!hConnect) {
		WinHttpCloseHandle(hSession);
		return "";
	}

	DWORD flags = useHttps ? WINHTTP_FLAG_SECURE : 0;
	HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path, NULL,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
	if (!hRequest) {
		WinHttpCloseHandle(hConnect);
		WinHttpCloseHandle(hSession);
		return "";
	}

	std::string responseBody;
	if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
		WinHttpReceiveResponse(hRequest, NULL)) {

		DWORD statusCode = 0;
		DWORD statusSize = sizeof(statusCode);
		WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
			WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);

		if (statusCode == 200) {
			DWORD bytesAvailable = 0;
			while (WinHttpQueryDataAvailable(hRequest, &bytesAvailable) && bytesAvailable > 0) {
				std::vector<char> buffer(bytesAvailable + 1, 0);
				DWORD bytesRead = 0;
				if (WinHttpReadData(hRequest, buffer.data(), bytesAvailable, &bytesRead) && bytesRead > 0) {
					responseBody.append(buffer.data(), bytesRead);
				}
			}
		}
	}

	WinHttpCloseHandle(hRequest);
	WinHttpCloseHandle(hConnect);
	WinHttpCloseHandle(hSession);
	return responseBody;
}





int CLyricsPlayerDlg::GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
	UINT num = 0;
	UINT size = 0;
	Gdiplus::GetImageEncodersSize(&num, &size);
	if (size == 0) return -1;

	std::vector<BYTE> buffer(size);
	Gdiplus::ImageCodecInfo* pImageCodecInfo = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
	Gdiplus::GetImageEncoders(num, size, pImageCodecInfo);

	for (UINT j = 0; j < num; ++j) {
		if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
			*pClsid = pImageCodecInfo[j].Clsid;
			return static_cast<int>(j);
		}
	}
	return -1;
}

bool CLyricsPlayerDlg::SaveAsRealJpegAndFolderJpg(const std::string& rawImageData, const CString& albumFolderPath) {
	if (rawImageData.size() < 512) return false;

	// Rohdaten in GDI+-Bitmap laden (erkennt PNG, JPG, BMP etc.)
	std::vector<unsigned char> vec(rawImageData.begin(), rawImageData.end());
	Gdiplus::Bitmap* pBmp = CreateBitmapFromMemory(vec);
	if (!pBmp) return false;

	CLSID jpegClsid;
	if (GetEncoderClsid(L"image/jpeg", &jpegClsid) == -1) {
		delete pBmp;
		return false;
	}

	// JPEG-Qualität auf 92% setzen
	Gdiplus::EncoderParameters encoderParams;
	encoderParams.Count = 1;
	encoderParams.Parameter[0].Guid = Gdiplus::EncoderQuality;
	encoderParams.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
	encoderParams.Parameter[0].NumberOfValues = 1;
	ULONG quality = 92;
	encoderParams.Parameter[0].Value = &quality;

	CString coverPath = albumFolderPath + L"\\cover.jpg";
	CString folderPath = albumFolderPath + L"\\Folder.jpg";

	// Als echtes JPEG speichern (cover.jpg & Folder.jpg für WMP/Explorer)
	Gdiplus::Status st1 = pBmp->Save(coverPath, &jpegClsid, &encoderParams);
	Gdiplus::Status st2 = pBmp->Save(folderPath, &jpegClsid, &encoderParams);

	delete pBmp;
	return (st1 == Gdiplus::Ok && st2 == Gdiplus::Ok);
}




void CLyricsPlayerDlg::EmbedCoverInAlbumMp3s(const CString& albumFolderPath, const CString& jpegFilePath) {
	// 1. Fertige JPEG-Datei in den Speicher laden
	std::ifstream imgFile(jpegFilePath.GetString(), std::ios::binary);
	if (!imgFile.is_open()) return;

	std::vector<unsigned char> jpegBytes((std::istreambuf_iterator<char>(imgFile)),
		std::istreambuf_iterator<char>());
	imgFile.close();
	if (jpegBytes.empty()) return;

	// 2. Alle MP3-Dateien im Album-Ordner durchgehen
	fs::path folder(albumFolderPath.GetString());
	std::error_code ec;
	if (!fs::exists(folder, ec) || !fs::is_directory(folder, ec)) return;

	for (fs::directory_iterator it(folder, ec); it != fs::directory_iterator(); it.increment(ec)) {
		if (ec) { ec.clear(); continue; }
		if (!fs::is_regular_file(it->path(), ec)) continue;

		CString mp3Path = it->path().c_str();
		if (!IsMp3File(mp3Path)) continue;

		// Falls genau diese MP3 gerade abgespielt wird -> Position merken & Media Foundation kurz freigeben
		bool wasPlayingCurrent = (m_currentMp3Path.CompareNoCase(mp3Path) == 0);
		bool wasPaused = m_isPaused;
		long savedPosMs = 0;

		if (wasPlayingCurrent) {
			if (m_pMediaSession) {
				IMFClock* pClock = nullptr;
				if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
					IMFPresentationClock* pPresClock = nullptr;
					if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
						MFTIME time100ns = 0;
						if (SUCCEEDED(pPresClock->GetTime(&time100ns))) {
							savedPosMs = static_cast<long>(time100ns / 10000);
						}
						pPresClock->Release();
					}
					pClock->Release();
				}
			}
			CleanupMediaFoundation();
		}

		EmbedApicIntoSingleMp3(mp3Path, jpegBytes);

		// Falls sie gerade lief, nahtlos an derselben Position fortsetzen
		if (wasPlayingCurrent) {
			PlayMp3(mp3Path);
			if (m_pMediaSession && savedPosMs > 0) {
				PROPVARIANT varPos;
				PropVariantInit(&varPos);
				varPos.vt = VT_I8;
				varPos.hVal.QuadPart = static_cast<LONGLONG>(savedPosMs) * 10000;
				m_pMediaSession->Start(&GUID_NULL, &varPos);
				PropVariantClear(&varPos);
			}
			if (wasPaused) {
				OnBnClickedBtnPause();
			}
		}
	}
}







bool CLyricsPlayerDlg::EmbedApicIntoSingleMp3(const CString& mp3Path, const std::vector<unsigned char>& jpegBytes) {
	std::ifstream inFile(mp3Path.GetString(), std::ios::binary);
	if (!inFile.is_open()) return false;

	std::vector<unsigned char> fileData((std::istreambuf_iterator<char>(inFile)),
		std::istreambuf_iterator<char>());
	inFile.close();
	if (fileData.size() < 10) return false;

	// APIC-Frame-Inhalt bauen:
	// Encoding (0x00) + "image/jpeg\0" + PictureType FrontCover (0x03) + Description "\0" + JPEG-Daten
	const char* mime = "image/jpeg";
	std::vector<unsigned char> apicPayload;
	apicPayload.reserve(14 + jpegBytes.size());
	apicPayload.push_back(0x00); // ISO-8859-1
	apicPayload.insert(apicPayload.end(), mime, mime + 11); // inkl. '\0'
	apicPayload.push_back(0x03); // Front Cover
	apicPayload.push_back(0x00); // Leere Beschreibung '\0'
	apicPayload.insert(apicPayload.end(), jpegBytes.begin(), jpegBytes.end());

	// 10-Byte ID3v2.3 Frame-Header für "APIC"
	uint32_t apicSize = static_cast<uint32_t>(apicPayload.size());
	unsigned char apicHeader[10] = {
		'A', 'P', 'I', 'C',
		static_cast<unsigned char>((apicSize >> 24) & 0xFF),
		static_cast<unsigned char>((apicSize >> 16) & 0xFF),
		static_cast<unsigned char>((apicSize >> 8) & 0xFF),
		static_cast<unsigned char>(apicSize & 0xFF),
		0x00, 0x00 // Flags
	};

	std::vector<unsigned char> existingFrames;
	size_t audioOffset = 0;

	// Prüfen, ob bereits ein ID3v2-Tag existiert -> alte Frames (ohne alte APICs) übernehmen
	if (fileData[0] == 'I' && fileData[1] == 'D' && fileData[2] == '3') {
		unsigned char verMajor = fileData[3];
		size_t oldTagSize = ((fileData[6] & 0x7F) << 21) |
			((fileData[7] & 0x7F) << 14) |
			((fileData[8] & 0x7F) << 7) |
			(fileData[9] & 0x7F);
		audioOffset = 10 + oldTagSize;
		if (audioOffset > fileData.size()) audioOffset = fileData.size();

		size_t pos = 10;
		while (pos + 10 <= audioOffset && fileData[pos] != 0) {
			std::string fid(reinterpret_cast<char*>(&fileData[pos]), 4);
			size_t fsize = (verMajor == 4)
				? (((fileData[pos + 4] & 0x7F) << 21) | ((fileData[pos + 5] & 0x7F) << 14) | ((fileData[pos + 6] & 0x7F) << 7) | (fileData[pos + 7] & 0x7F))
				: ((static_cast<size_t>(fileData[pos + 4]) << 24) | (static_cast<size_t>(fileData[pos + 5]) << 16) | (static_cast<size_t>(fileData[pos + 6]) << 8) | static_cast<size_t>(fileData[pos + 7]));

			if (fsize == 0 || pos + 10 + fsize > audioOffset) break;

			// Alle bestehenden Frames außer alten APIC-Covern beibehalten (bei v2.3)
			if (fid != "APIC" && verMajor == 3) {
				existingFrames.insert(existingFrames.end(), fileData.begin() + pos, fileData.begin() + pos + 10 + fsize);
			}
			pos += 10 + fsize;
		}
	}

	// Neuen ID3v2.3-Block zusammensetzen (bestehende Frames + neues APIC + 512 Bytes Padding)
	size_t paddingSize = 512;
	uint32_t newTagSize = static_cast<uint32_t>(existingFrames.size() + 10 + apicPayload.size() + paddingSize);

	unsigned char id3Header[10] = {
		'I', 'D', '3',
		0x03, 0x00, // ID3v2.3 (wird von Windows Media Player & Explorer am besten unterstützt)
		0x00,       // Flags
		static_cast<unsigned char>((newTagSize >> 21) & 0x7F),
		static_cast<unsigned char>((newTagSize >> 14) & 0x7F),
		static_cast<unsigned char>((newTagSize >> 7) & 0x7F),
		static_cast<unsigned char>(newTagSize & 0x7F)
	};

	// MP3-Datei mit neuem ID3v2.3-Header + Audiodaten überschreiben
	std::ofstream outFile(mp3Path.GetString(), std::ios::binary | std::ios::trunc);
	if (!outFile.is_open()) return false;

	outFile.write(reinterpret_cast<char*>(id3Header), 10);
	if (!existingFrames.empty()) {
		outFile.write(reinterpret_cast<char*>(existingFrames.data()), existingFrames.size());
	}
	outFile.write(reinterpret_cast<char*>(apicHeader), 10);
	outFile.write(reinterpret_cast<char*>(apicPayload.data()), apicPayload.size());

	std::vector<char> padding(paddingSize, 0);
	outFile.write(padding.data(), padding.size());

	if (audioOffset < fileData.size()) {
		outFile.write(reinterpret_cast<char*>(&fileData[audioOffset]), fileData.size() - audioOffset);
	}
	outFile.close();
	return true;
}


bool CLyricsPlayerDlg::EmbedLyricsIntoSingleMp3(const CString& mp3Path, const CString& lyricsText) {
	if (lyricsText.IsEmpty()) return false;

	std::ifstream inFile(mp3Path.GetString(), std::ios::binary);
	if (!inFile.is_open()) return false;

	std::vector<unsigned char> fileData((std::istreambuf_iterator<char>(inFile)),
		std::istreambuf_iterator<char>());
	inFile.close();
	if (fileData.size() < 10) return false;

	// USLT-Frame-Payload bauen (UTF-16LE mit BOM = 0x01, Sprache "eng", leere Beschreibung 0x00 0x00, Text)
	std::vector<unsigned char> usltPayload;
	usltPayload.push_back(0x01); // Encoding: UTF-16 mit BOM
	usltPayload.push_back('e');
	usltPayload.push_back('n');
	usltPayload.push_back('g');
	usltPayload.push_back(0xFF); // BOM für leere Beschreibung
	usltPayload.push_back(0xFE);
	usltPayload.push_back(0x00); // Null-Terminator Beschreibung
	usltPayload.push_back(0x00);
	usltPayload.push_back(0xFF); // BOM für Lyrics-Text
	usltPayload.push_back(0xFE);

	int len = lyricsText.GetLength();
	const wchar_t* wstr = lyricsText.GetString();
	for (int i = 0; i < len; ++i) {
		wchar_t ch = wstr[i];
		usltPayload.push_back(static_cast<unsigned char>(ch & 0xFF));
		usltPayload.push_back(static_cast<unsigned char>((ch >> 8) & 0xFF));
	}

	uint32_t usltSize = static_cast<uint32_t>(usltPayload.size());
	unsigned char usltHeader[10] = {
		'U', 'S', 'L', 'T',
		static_cast<unsigned char>((usltSize >> 24) & 0xFF),
		static_cast<unsigned char>((usltSize >> 16) & 0xFF),
		static_cast<unsigned char>((usltSize >> 8) & 0xFF),
		static_cast<unsigned char>(usltSize & 0xFF),
		0x00, 0x00
	};

	std::vector<unsigned char> existingFrames;
	size_t audioOffset = 0;

	if (fileData[0] == 'I' && fileData[1] == 'D' && fileData[2] == '3') {
		unsigned char verMajor = fileData[3];
		size_t oldTagSize = ((fileData[6] & 0x7F) << 21) |
			((fileData[7] & 0x7F) << 14) |
			((fileData[8] & 0x7F) << 7) |
			(fileData[9] & 0x7F);
		audioOffset = 10 + oldTagSize;
		if (audioOffset > fileData.size()) audioOffset = fileData.size();

		size_t pos = 10;
		while (pos + 10 <= audioOffset && fileData[pos] != 0) {
			std::string fid(reinterpret_cast<char*>(&fileData[pos]), 4);
			size_t fsize = (verMajor == 4)
				? (((fileData[pos + 4] & 0x7F) << 21) | ((fileData[pos + 5] & 0x7F) << 14) | ((fileData[pos + 6] & 0x7F) << 7) | (fileData[pos + 7] & 0x7F))
				: ((static_cast<size_t>(fileData[pos + 4]) << 24) | (static_cast<size_t>(fileData[pos + 5]) << 16) | (static_cast<size_t>(fileData[pos + 6]) << 8) | static_cast<size_t>(fileData[pos + 7]));

			if (fsize == 0 || pos + 10 + fsize > audioOffset) break;

			// Alle bestehenden Frames (inklusive APIC-Cover!) außer alten USLT-Lyrics behalten
			if (fid != "USLT" && verMajor == 3) {
				existingFrames.insert(existingFrames.end(), fileData.begin() + pos, fileData.begin() + pos + 10 + fsize);
			}
			pos += 10 + fsize;
		}
	}

	size_t paddingSize = 512;
	uint32_t newTagSize = static_cast<uint32_t>(existingFrames.size() + 10 + usltPayload.size() + paddingSize);

	unsigned char id3Header[10] = {
		'I', 'D', '3', 0x03, 0x00, 0x00,
		static_cast<unsigned char>((newTagSize >> 21) & 0x7F),
		static_cast<unsigned char>((newTagSize >> 14) & 0x7F),
		static_cast<unsigned char>((newTagSize >> 7) & 0x7F),
		static_cast<unsigned char>(newTagSize & 0x7F)
	};

	std::ofstream outFile(mp3Path.GetString(), std::ios::binary | std::ios::trunc);
	if (!outFile.is_open()) return false;

	outFile.write(reinterpret_cast<char*>(id3Header), 10);
	if (!existingFrames.empty()) {
		outFile.write(reinterpret_cast<char*>(existingFrames.data()), existingFrames.size());
	}
	outFile.write(reinterpret_cast<char*>(usltHeader), 10);
	outFile.write(reinterpret_cast<char*>(usltPayload.data()), usltPayload.size());

	std::vector<char> padding(paddingSize, 0);
	outFile.write(padding.data(), padding.size());

	if (audioOffset < fileData.size()) {
		outFile.write(reinterpret_cast<char*>(&fileData[audioOffset]), fileData.size() - audioOffset);
	}
	outFile.close();
	return true;
}


struct UpdateLibThreadParams {
	CLyricsPlayerDlg* pDlg;
	bool useItunes;
	bool useMusicBrainz;
	bool useDeezer;
	bool useLrcGet;
};

void CLyricsPlayerDlg::OnBnClickedBtnUpdateLib() {
	if (m_pWorkerThread != nullptr) return;

	m_isScanning = true;
	EnableWindow(FALSE);
	BeginWaitCursor();

	if (GetDlgItem(IDC_BTN_SCAN))       GetDlgItem(IDC_BTN_SCAN)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_UPDATE_LIB)) GetDlgItem(IDC_BTN_UPDATE_LIB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_CLEAR_DB)) GetDlgItem(IDC_BTN_CLEAR_DB)->EnableWindow(FALSE);
	if (GetDlgItem(IDC_BTN_OPEN_DB)) GetDlgItem(IDC_BTN_OPEN_DB)->EnableWindow(FALSE);

	if (m_pScanDlg == nullptr) {
		m_pScanDlg = new CScanProgressDlg(this);
		m_pScanDlg->Create(IDD_SCAN_DIALOG, this);
		m_pScanDlg->SetStatusText(L"Aktualisiere Musikbibliothek (Cover & Lyrics)...");
		m_pScanDlg->SetTotalFiles(100);
		m_pScanDlg->CenterWindow(this);
		m_pScanDlg->ShowWindow(SW_SHOW);
		m_pScanDlg->UpdateWindow();
	}

	UpdateLibThreadParams* pParams = new UpdateLibThreadParams();
	pParams->pDlg = this;
	pParams->useItunes = (m_chkItunes.GetCheck() == BST_CHECKED);
	pParams->useMusicBrainz = (m_chkMusicBrainz.GetCheck() == BST_CHECKED);
	pParams->useDeezer = (m_chkDeezer.GetCheck() == BST_CHECKED);
	pParams->useLrcGet = (m_chkLrcGet.GetCheck() == BST_CHECKED);

	m_bCancelThread = false;
	m_isDbWriting = true;

	m_pWorkerThread = AfxBeginThread(UpdateLibraryThreadProc, pParams);
}


UINT AFX_CDECL CLyricsPlayerDlg::UpdateLibraryThreadProc(LPVOID pParam) {
	UpdateLibThreadParams* pParams = reinterpret_cast<UpdateLibThreadParams*>(pParam);
	CLyricsPlayerDlg* pDlg = pParams->pDlg;
	bool useItunes = pParams->useItunes;
	bool useMusicBrainz = pParams->useMusicBrainz;
	bool useDeezer = pParams->useDeezer;
	bool useLrcGet = pParams->useLrcGet;
	delete pParams;

	// 1. Alle Einträge aus der SQLite-Datenbank holen
	struct DbTrackRow {
		CString artist;
		CString album;
		CString title;
		CString filePath;
	};
	std::vector<DbTrackRow> allTracks;

	sqlite3* db = nullptr;
	if (sqlite3_open(pDlg->m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		const char* sql = "SELECT Artist, Album, Title, FilePath FROM Tracks ORDER BY Artist COLLATE NOCASE ASC, Album COLLATE NOCASE ASC;";
		sqlite3_stmt* stmt = nullptr;
		if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
			while (sqlite3_step(stmt) == SQLITE_ROW) {
				DbTrackRow row;
				row.artist = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
				row.album = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
				row.title = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
				row.filePath = pDlg->FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
				allTracks.push_back(row);
			}
			sqlite3_finalize(stmt);
		}
		sqlite3_close(db);
	}

	int total = static_cast<int>(allTracks.size());
	if (total == 0) {
		::MessageBox(pDlg->GetSafeHwnd(), L"Keine Einträge in der Tabelle 'Tracks' der aktuellen Datenbank gefunden!", L"Update-Diagnose", MB_ICONWARNING);
		pDlg->PostMessage(WM_USER_SCAN_FINISHED, 0, 0);
		return 0;
	}

	pDlg->PostMessage(WM_USER_SCAN_PROGRESS, 0, static_cast<LPARAM>(total));

	std::set<std::wstring> processedAlbumFolders;
	int existingFiles = 0;
	int coversSaved = 0;
	int lyricsSaved = 0;
	CString firstSampleInfo;

	// 2. Jeden Song durchgehen (nur cover.jpg, Folder.jpg & .lrc auf Festplatte speichern, kein Einbetten)
	for (int i = 0; i < total; ++i) {
		if (pDlg->m_bCancelThread) break;

		const DbTrackRow& track = allTracks[i];
		fs::path mp3P(track.filePath.GetString());
		std::error_code ec;

		if (!fs::exists(mp3P, ec)) {
			if (firstSampleInfo.IsEmpty()) {
				firstSampleInfo.Format(L"Datei fehlt auf Festplatte:\n%s", track.filePath);
			}
			if ((i + 1) % 5 == 0 || (i + 1) == total) {
				pDlg->PostMessage(WM_USER_SCAN_PROGRESS, static_cast<WPARAM>(i + 1), static_cast<LPARAM>(total));
			}
			continue;
		}
		existingFiles++;

		CString albumFolder = mp3P.parent_path().c_str();
		CString coverJpg = albumFolder + L"\\cover.jpg";
		CString folderJpg = albumFolder + L"\\Folder.jpg";
		Mp3TagInfo tags = pDlg->ReadAudioTags(track.filePath);

		CString searchArtist = !tags.artist.IsEmpty() ? tags.artist : track.artist;
		CString searchAlbum = !tags.album.IsEmpty() ? tags.album : track.album;
		CString searchTitle = !tags.title.IsEmpty() ? tags.title : track.title;

		if (searchArtist.IsEmpty() || searchArtist.CompareNoCase(L"Unbekannter Interpret") == 0) {
			searchArtist = mp3P.parent_path().parent_path().filename().c_str();
		}
		if (searchAlbum.IsEmpty() || searchAlbum.CompareNoCase(L"Unbekanntes Album") == 0) {
			searchAlbum = mp3P.parent_path().filename().c_str();
		}
		if (searchTitle.IsEmpty()) {
			searchTitle = mp3P.stem().c_str();
		}

		if (firstSampleInfo.IsEmpty()) {
			firstSampleInfo.Format(L"1. Datei: %s\nInterpret: '%s'\nAlbum: '%s'\nTitel: '%s'",
				track.filePath, searchArtist, searchAlbum, searchTitle);
		}

		// --- A) COVER PRÜFEN & ALS cover.jpg / Folder.jpg SPEICHERN ---
		std::wstring folderKey = albumFolder.GetString();
		if (processedAlbumFolders.find(folderKey) == processedAlbumFolders.end()) {
			processedAlbumFolders.insert(folderKey);

			ec.clear();
			bool hasLocalCover = fs::exists(coverJpg.GetString(), ec);
			bool newlyDownloaded = false;

			if (!hasLocalCover) {
				if (useItunes && pDlg->TryDownloadFromItunes(searchArtist, searchAlbum, coverJpg)) {
					hasLocalCover = true;
					newlyDownloaded = true;
				}
				else if (useMusicBrainz && pDlg->TryDownloadFromMusicBrainz(searchArtist, searchAlbum, coverJpg)) {
					hasLocalCover = true;
					newlyDownloaded = true;
				}
				else if (useDeezer && pDlg->TryDownloadFromDeezer(searchArtist, searchAlbum, coverJpg)) {
					hasLocalCover = true;
					newlyDownloaded = true;
				}
			}

			ec.clear();
			if (hasLocalCover && fs::exists(coverJpg.GetString(), ec)) {
				fs::copy_file(coverJpg.GetString(), folderJpg.GetString(), fs::copy_options::overwrite_existing, ec);
				if (newlyDownloaded) coversSaved++;
			}
		}

		// --- B) LYRICS PRÜFEN & ALS .lrc SPEICHERN ---
		fs::path lrcP = mp3P;
		lrcP.replace_extension(L".lrc");
		ec.clear();

		if (useLrcGet && !fs::exists(lrcP, ec)) {
			bool embeddedHasTimestamps = (tags.lyrics.Find(L"[0") != -1 || tags.lyrics.Find(L"[1") != -1 || tags.lyrics.Find(L"[2") != -1);

			if (embeddedHasTimestamps) {
				std::ofstream outFile(lrcP.c_str(), std::ios::binary | std::ios::trunc);
				if (outFile.is_open()) {
					std::string utf8Lyrics = pDlg->ToUtf8(tags.lyrics);
					outFile.write(utf8Lyrics.data(), utf8Lyrics.size());
					outFile.close();
					lyricsSaved++;
				}
			}
			else {
				Mp3TagInfo lrcQueryTags;
				lrcQueryTags.artist = searchArtist;
				lrcQueryTags.album = searchAlbum;
				lrcQueryTags.title = searchTitle;

				bool ok = pDlg->DownloadLyricsFromLrcLib(track.filePath, lrcQueryTags, 0);
				if (!ok && !searchAlbum.IsEmpty()) {
					lrcQueryTags.album.Empty();
					ok = pDlg->DownloadLyricsFromLrcLib(track.filePath, lrcQueryTags, 0);
				}

				if (ok) {
					lyricsSaved++;
				}
				else if (!tags.lyrics.IsEmpty()) {
					std::ofstream outFile(lrcP.c_str(), std::ios::binary | std::ios::trunc);
					if (outFile.is_open()) {
						std::string utf8Lyrics = pDlg->ToUtf8(tags.lyrics);
						outFile.write(utf8Lyrics.data(), utf8Lyrics.size());
						outFile.close();
						lyricsSaved++;
					}
				}
			}
		}

		if ((i + 1) % 5 == 0 || (i + 1) == total) {
			pDlg->PostMessage(WM_USER_SCAN_PROGRESS, static_cast<WPARAM>(i + 1), static_cast<LPARAM>(total));
		}
	}

	CString debugSummary;
/*	debugSummary.Format(
		L"DB-Einträge: %d | Gefunden auf HDD: %d\nNeue Cover: %d | Neue Lyrics: %d\nFlags: iTunes=%d, MB=%d, Deezer=%d, LRC=%d\n\n%s",
		total, existingFiles, coversSaved, lyricsSaved,
		useItunes ? 1 : 0, useMusicBrainz ? 1 : 0, useDeezer ? 1 : 0, useLrcGet ? 1 : 0,
		firstSampleInfo);*/

	debugSummary.Format(
		L"Die Aktualisierung der Musikbibliothek wurde abgeschlossen:\n\n"
		L"• Neue Album-Cover geladen: %d\n"
		L"• Neue Songtexte (.lrc) geladen: %d\n"
		L"• Datenbank-Einträge: %d",
		L"• Gefunden auf der Festplatte: %d",
		coversSaved,
		lyricsSaved,
		total,
		existingFiles
		);

	//::MessageBox(pDlg->GetSafeHwnd(), debugSummary, L"Update-Diagnose", MB_ICONINFORMATION);
	AfxMessageBox(debugSummary, MB_OK | MB_ICONINFORMATION);
	// 3. Nach dem Update das TreeView frisch mit den neuen Covern aus der DB laden
	return LoadOnlyThreadProc(pDlg);
}






bool CLyricsPlayerDlg::EmbedCoverAndLyricsIntoMp3(const CString& mp3Path, const std::vector<unsigned char>& jpegBytes, const CString& lyricsText) {
	if (!IsMp3File(mp3Path)) return false;
	if (jpegBytes.empty() && lyricsText.IsEmpty()) return false;

	// Falls diese MP3 gerade läuft -> Position merken und Media Foundation kurz freigeben
	bool wasPlayingCurrent = (m_currentMp3Path.CompareNoCase(mp3Path) == 0);
	bool wasPaused = m_isPaused;
	long savedPosMs = 0;

	if (wasPlayingCurrent) {
		if (m_pMediaSession) {
			IMFClock* pClock = nullptr;
			if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
				IMFPresentationClock* pPresClock = nullptr;
				if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
					MFTIME time100ns = 0;
					if (SUCCEEDED(pPresClock->GetTime(&time100ns))) {
						savedPosMs = static_cast<long>(time100ns / 10000);
					}
					pPresClock->Release();
				}
				pClock->Release();
			}
		}
		CleanupMediaFoundation();
	}

	bool result = false;
	std::ifstream inFile(mp3Path.GetString(), std::ios::binary);
	if (inFile.is_open()) {
		std::vector<unsigned char> fileData((std::istreambuf_iterator<char>(inFile)),
			std::istreambuf_iterator<char>());
		inFile.close();

		if (fileData.size() >= 10) {
			std::vector<unsigned char> existingFrames;
			size_t audioOffset = 0;

			// Bestehenden ID3v2-Header prüfen und alte Frames (außer APIC/USLT, falls neu vorhanden) sichern
			if (fileData[0] == 'I' && fileData[1] == 'D' && fileData[2] == '3') {
				unsigned char verMajor = fileData[3];
				size_t oldTagSize = ((fileData[6] & 0x7F) << 21) |
					((fileData[7] & 0x7F) << 14) |
					((fileData[8] & 0x7F) << 7) |
					(fileData[9] & 0x7F);
				audioOffset = 10 + oldTagSize;
				if (audioOffset > fileData.size()) audioOffset = fileData.size();

				size_t pos = 10;
				while (pos + 10 <= audioOffset && fileData[pos] != 0) {
					std::string fid(reinterpret_cast<char*>(&fileData[pos]), 4);
					size_t fsize = (verMajor == 4)
						? (((fileData[pos + 4] & 0x7F) << 21) | ((fileData[pos + 5] & 0x7F) << 14) | ((fileData[pos + 6] & 0x7F) << 7) | (fileData[pos + 7] & 0x7F))
						: ((static_cast<size_t>(fileData[pos + 4]) << 24) | (static_cast<size_t>(fileData[pos + 5]) << 16) | (static_cast<size_t>(fileData[pos + 6]) << 8) | static_cast<size_t>(fileData[pos + 7]));

					if (fsize == 0 || pos + 10 + fsize > audioOffset) break;

					bool skipApic = (!jpegBytes.empty() && fid == "APIC");
					bool skipUslt = (!lyricsText.IsEmpty() && fid == "USLT");

					if (!skipApic && !skipUslt && verMajor == 3) {
						existingFrames.insert(existingFrames.end(), fileData.begin() + pos, fileData.begin() + pos + 10 + fsize);
					}
					pos += 10 + fsize;
				}
			}

			// 1. Optionalen APIC-Frame (Cover) vorbereiten
			std::vector<unsigned char> apicBlock;
			if (!jpegBytes.empty()) {
				const char* mime = "image/jpeg";
				std::vector<unsigned char> apicPayload;
				apicPayload.reserve(14 + jpegBytes.size());
				apicPayload.push_back(0x00);
				apicPayload.insert(apicPayload.end(), mime, mime + 11);
				apicPayload.push_back(0x03); // Front Cover
				apicPayload.push_back(0x00);
				apicPayload.insert(apicPayload.end(), jpegBytes.begin(), jpegBytes.end());

				uint32_t apicSize = static_cast<uint32_t>(apicPayload.size());
				unsigned char apicHeader[10] = {
					'A', 'P', 'I', 'C',
					static_cast<unsigned char>((apicSize >> 24) & 0xFF),
					static_cast<unsigned char>((apicSize >> 16) & 0xFF),
					static_cast<unsigned char>((apicSize >> 8) & 0xFF),
					static_cast<unsigned char>(apicSize & 0xFF),
					0x00, 0x00
				};
				apicBlock.insert(apicBlock.end(), apicHeader, apicHeader + 10);
				apicBlock.insert(apicBlock.end(), apicPayload.begin(), apicPayload.end());
			}

			// 2. Optionalen USLT-Frame (Lyrics) vorbereiten
			std::vector<unsigned char> usltBlock;
			if (!lyricsText.IsEmpty()) {
				std::vector<unsigned char> usltPayload;
				usltPayload.push_back(0x01); // UTF-16LE mit BOM
				usltPayload.push_back('e'); usltPayload.push_back('n'); usltPayload.push_back('g');
				usltPayload.push_back(0xFF); usltPayload.push_back(0xFE);
				usltPayload.push_back(0x00); usltPayload.push_back(0x00);
				usltPayload.push_back(0xFF); usltPayload.push_back(0xFE);

				int len = lyricsText.GetLength();
				const wchar_t* wstr = lyricsText.GetString();
				for (int i = 0; i < len; ++i) {
					wchar_t ch = wstr[i];
					usltPayload.push_back(static_cast<unsigned char>(ch & 0xFF));
					usltPayload.push_back(static_cast<unsigned char>((ch >> 8) & 0xFF));
				}

				uint32_t usltSize = static_cast<uint32_t>(usltPayload.size());
				unsigned char usltHeader[10] = {
					'U', 'S', 'L', 'T',
					static_cast<unsigned char>((usltSize >> 24) & 0xFF),
					static_cast<unsigned char>((usltSize >> 16) & 0xFF),
					static_cast<unsigned char>((usltSize >> 8) & 0xFF),
					static_cast<unsigned char>(usltSize & 0xFF),
					0x00, 0x00
				};
				usltBlock.insert(usltBlock.end(), usltHeader, usltHeader + 10);
				usltBlock.insert(usltBlock.end(), usltPayload.begin(), usltPayload.end());
			}

			// 3. Gesamten ID3v2.3-Header + Audiodaten schreiben
			size_t paddingSize = 512;
			uint32_t newTagSize = static_cast<uint32_t>(existingFrames.size() + apicBlock.size() + usltBlock.size() + paddingSize);

			unsigned char id3Header[10] = {
				'I', 'D', '3', 0x03, 0x00, 0x00,
				static_cast<unsigned char>((newTagSize >> 21) & 0x7F),
				static_cast<unsigned char>((newTagSize >> 14) & 0x7F),
				static_cast<unsigned char>((newTagSize >> 7) & 0x7F),
				static_cast<unsigned char>(newTagSize & 0x7F)
			};

			std::ofstream outFile(mp3Path.GetString(), std::ios::binary | std::ios::trunc);
			if (outFile.is_open()) {
				outFile.write(reinterpret_cast<char*>(id3Header), 10);
				if (!existingFrames.empty()) outFile.write(reinterpret_cast<char*>(existingFrames.data()), existingFrames.size());
				if (!apicBlock.empty())      outFile.write(reinterpret_cast<char*>(apicBlock.data()), apicBlock.size());
				if (!usltBlock.empty())      outFile.write(reinterpret_cast<char*>(usltBlock.data()), usltBlock.size());

				std::vector<char> padding(paddingSize, 0);
				outFile.write(padding.data(), padding.size());

				if (audioOffset < fileData.size()) {
					outFile.write(reinterpret_cast<char*>(&fileData[audioOffset]), fileData.size() - audioOffset);
				}
				outFile.close();
				result = true;
			}
		}
	}

	// Falls Song vorher lief -> nahtlos an derselben Position fortsetzen
	if (wasPlayingCurrent) {
		PlayMp3(mp3Path);
		if (m_pMediaSession && savedPosMs > 0) {
			PROPVARIANT varPos;
			PropVariantInit(&varPos);
			varPos.vt = VT_I8;
			varPos.hVal.QuadPart = static_cast<LONGLONG>(savedPosMs) * 10000;
			m_pMediaSession->Start(&GUID_NULL, &varPos);
			PropVariantClear(&varPos);
		}
		if (wasPaused) {
			OnBnClickedBtnPause();
		}
	}

	return result;
}







void CLyricsPlayerDlg::OnEmbedMedia() {
	HTREEITEM hTarget = m_hContextTreeItem;
	m_hContextTreeItem = NULL;
	if (hTarget == NULL) return;

	std::vector<CString> mp3FilesToProcess;
	CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTarget));

	if (pTrackPath != nullptr) {
		// Fall 1: Einzelner Titel wurde angeklickt -> nur diese eine MP3
		mp3FilesToProcess.push_back(*pTrackPath);
	}
	else if (m_treeMusic.GetParentItem(hTarget) != NULL) {
		// Fall 2: Album-Knoten wurde angeklickt -> alle Kind-Titel des Albums sammeln
		HTREEITEM hChild = m_treeMusic.GetChildItem(hTarget);
		while (hChild != NULL) {
			CString* pChildPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hChild));
			if (pChildPath != nullptr) {
				mp3FilesToProcess.push_back(*pChildPath);
			}
			hChild = m_treeMusic.GetNextSiblingItem(hChild);
		}
	}

	if (mp3FilesToProcess.empty()) return;

	BeginWaitCursor();

	// Album-Ordner und cover.jpg einmalig einlesen
	fs::path firstP(mp3FilesToProcess[0].GetString());
	CString albumFolder = firstP.parent_path().c_str();
	CString coverPath = albumFolder + L"\\cover.jpg";

	std::vector<unsigned char> jpegBytes;
	std::error_code ec;
	if (fs::exists(coverPath.GetString(), ec)) {
		std::ifstream imgFile(coverPath.GetString(), std::ios::binary);
		if (imgFile.is_open()) {
			jpegBytes.assign((std::istreambuf_iterator<char>(imgFile)), std::istreambuf_iterator<char>());
			imgFile.close();
		}
	}

	int embeddedCount = 0;
	for (size_t i = 0; i < mp3FilesToProcess.size(); ++i) {
		const CString& mp3Path = mp3FilesToProcess[i];

		// Zugehörige .lrc-Datei für diesen Track lesen (falls vorhanden)
		fs::path lrcPath(mp3Path.GetString());
		lrcPath.replace_extension(L".lrc");
		CString lyricsText;

		if (fs::exists(lrcPath, ec)) {
#ifdef _DEBUG
#undef new
#endif
			std::wifstream lrcIn(lrcPath.c_str());
			lrcIn.imbue(std::locale(lrcIn.getloc(), new std::codecvt_utf8<wchar_t>));
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
			std::wstring content((std::istreambuf_iterator<wchar_t>(lrcIn)),
				std::istreambuf_iterator<wchar_t>());
			lrcIn.close();
			lyricsText = content.c_str();
		}

		if (!jpegBytes.empty() || !lyricsText.IsEmpty()) {
			if (EmbedCoverAndLyricsIntoMp3(mp3Path, jpegBytes, lyricsText)) {
				embeddedCount++;
			}
		}
	}

	EndWaitCursor();

	CString msg;
	if (embeddedCount > 0) {
		msg.Format(L"Cover und/oder Lyrics wurden erfolgreich in %d MP3-Datei(en) eingebettet.", embeddedCount);
		AfxMessageBox(msg, MB_ICONINFORMATION);
	}
	else {
		AfxMessageBox(L"Keine lokale cover.jpg oder .lrc-Datei zum Einbetten gefunden.", MB_ICONWARNING);
	}
}



void CLyricsPlayerDlg::UpdateLibraryStats() {
	if (!m_editStats.GetSafeHwnd()) return;

	int artistCount = 0;
	int albumCount = 0;
	int trackCount = 0;

	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		const char* sql =
			"SELECT "
			"COUNT(DISTINCT Artist COLLATE NOCASE), "
			"COUNT(DISTINCT (Artist || '|' || Album) COLLATE NOCASE), "
			"COUNT(*) "
			"FROM Tracks;";

		sqlite3_stmt* stmt = nullptr;
		if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
			if (sqlite3_step(stmt) == SQLITE_ROW) {
				artistCount = sqlite3_column_int(stmt, 0);
				albumCount = sqlite3_column_int(stmt, 1);
				trackCount = sqlite3_column_int(stmt, 2);
			}
			sqlite3_finalize(stmt);
		}
		sqlite3_close(db);
	}

	CString statsText;
	statsText.Format(L"Künstler: %d   Alben: %d   Titel: %d", artistCount, albumCount, trackCount);
	m_editStats.SetWindowText(statsText);
}





struct LoadLyricsThreadParams {
	CLyricsPlayerDlg* pDlg;
	std::vector<CString> filesToProcess;
	CString currentPlayingPath;
	long currentDurationSec;
};

struct LoadLyricsResultData {
	int loadedCount;
	bool currentTrackUpdated;
};




void CLyricsPlayerDlg::OnLoadLyrics() {
	HTREEITEM hTarget = m_hContextTreeItem;
	m_hContextTreeItem = NULL;
	if (hTarget == NULL) return;

	std::vector<CString> rawFiles;
	CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTarget));

	if (pTrackPath != nullptr) {
		// Fall 1: Einzelner Titel wurde angeklickt
		rawFiles.push_back(*pTrackPath);
	}
	else if (m_treeMusic.GetParentItem(hTarget) != NULL) {
		// Fall 2: Ganzes Album wurde angeklickt -> alle Titel des Albums sammeln
		HTREEITEM hChild = m_treeMusic.GetChildItem(hTarget);
		while (hChild != NULL) {
			CString* pChildPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hChild));
			if (pChildPath != nullptr) {
				rawFiles.push_back(*pChildPath);
			}
			hChild = m_treeMusic.GetNextSiblingItem(hChild);
		}
	}

	if (rawFiles.empty()) return;

	// Nur Dateien zulassen, für die nicht gerade schon ein Download läuft
	std::vector<CString> filesToProcess;
	{
		CSingleLock lock(&m_csLyricsJobs, TRUE);
		for (size_t i = 0; i < rawFiles.size(); ++i) {
			std::wstring key = rawFiles[i].GetString();
			for (size_t c = 0; c < key.size(); ++c) {
				if (key[c] >= L'A' && key[c] <= L'Z') key[c] += 32;
			}
			if (m_activeLyricsJobs.insert(key).second) {
				filesToProcess.push_back(rawFiles[i]);
			}
		}
	}

	if (filesToProcess.empty()) return;

	LoadLyricsThreadParams* pParams = new LoadLyricsThreadParams();
	pParams->pDlg = this;
	pParams->filesToProcess = std::move(filesToProcess);
	pParams->currentPlayingPath = m_currentMp3Path;
	pParams->currentDurationSec = (m_totalLengthMs > 0) ? (m_totalLengthMs / 1000) : 0;

	NotifyDownloadStarted();
	AfxBeginThread(LoadLyricsThreadProc, pParams);
}




UINT AFX_CDECL CLyricsPlayerDlg::LoadLyricsThreadProc(LPVOID pParam) {
	LoadLyricsThreadParams* pParams = reinterpret_cast<LoadLyricsThreadParams*>(pParam);
	CLyricsPlayerDlg* pDlg = pParams->pDlg;

	int loadedCount = 0;
	bool currentTrackUpdated = false;
	std::error_code ec;

	for (size_t i = 0; i < pParams->filesToProcess.size(); ++i) {
		const CString& mp3Path = pParams->filesToProcess[i];
		fs::path p(mp3Path.GetString());
		fs::path lrcPath = p;
		lrcPath.replace_extension(L".lrc");

		Mp3TagInfo tags = pDlg->ReadAudioTags(mp3Path);
		if (tags.artist.IsEmpty()) tags.artist = p.parent_path().parent_path().filename().c_str();
		if (tags.album.IsEmpty())  tags.album = p.parent_path().filename().c_str();
		if (tags.title.IsEmpty())  tags.title = p.stem().c_str();

		// Bei Album-Auswahl vorhandene .lrc-Dateien überspringen; bei Einzelauswahl neu laden
		if (pParams->filesToProcess.size() > 1 && fs::exists(lrcPath, ec)) {
			continue;
		}

		long durationSec = (pParams->currentPlayingPath.CompareNoCase(mp3Path) == 0) ? pParams->currentDurationSec : 0;

		bool ok = pDlg->DownloadLyricsFromLrcLib(mp3Path, tags, durationSec);
		if (!ok && durationSec > 0) {
			ok = pDlg->DownloadLyricsFromLrcLib(mp3Path, tags, 0);
		}

		if (ok) {
			loadedCount++;
			if (!pParams->currentPlayingPath.IsEmpty() && pParams->currentPlayingPath.CompareNoCase(mp3Path) == 0) {
				currentTrackUpdated = true;
			}
		}
	}

	// Bearbeitete Dateien wieder aus der Sperrliste entfernen
	{
		CSingleLock lock(&pDlg->m_csLyricsJobs, TRUE);
		for (size_t i = 0; i < pParams->filesToProcess.size(); ++i) {
			std::wstring key = pParams->filesToProcess[i].GetString();
			for (size_t c = 0; c < key.size(); ++c) {
				if (key[c] >= L'A' && key[c] <= L'Z') key[c] += 32;
			}
			pDlg->m_activeLyricsJobs.erase(key);
		}
	}

	delete pParams;

	LoadLyricsResultData* pRes = new LoadLyricsResultData();
	pRes->loadedCount = loadedCount;
	pRes->currentTrackUpdated = currentTrackUpdated;

	if (pDlg != nullptr && ::IsWindow(pDlg->GetSafeHwnd())) {
		pDlg->PostMessage(WM_USER_LYRICS_LOADED, 0, reinterpret_cast<LPARAM>(pRes));
	}
	else {
		delete pRes;
	}

	return 0;
}





LRESULT CLyricsPlayerDlg::OnLyricsLoaded(WPARAM wParam, LPARAM lParam) {

	

	LoadLyricsResultData* pRes = reinterpret_cast<LoadLyricsResultData*>(lParam);
	if (pRes == nullptr) return 0;

	// Wenn der aktuell laufende Song dabei war -> .lrc-Datei direkt neu in die ListBox laden
	if (pRes->currentTrackUpdated && !m_currentMp3Path.IsEmpty()) {
		fs::path lrcPath(m_currentMp3Path.GetString());
		lrcPath.replace_extension(L".lrc");
		LoadLrcFile(lrcPath.c_str());
	}

	CString msg;
	if (pRes->loadedCount > 0) {
		msg.Format(L"Lyrics für %d Titel erfolgreich heruntergeladen und gespeichert.", pRes->loadedCount);
		AfxMessageBox(msg, MB_ICONINFORMATION);
	}
	else {
		AfxMessageBox(L"Es wurden keine neuen Lyrics gefunden.", MB_ICONINFORMATION);
	}

	delete pRes;
	return 0;
}







bool CLyricsPlayerDlg::WriteId3TagsToMp3(const CString& mp3Path, const Mp3TagInfo& newTags) {
	if (!IsMp3File(mp3Path)) return false;

	// Falls diese MP3 gerade abgespielt wird -> Position merken & Media Foundation kurz freigeben
	bool wasPlayingCurrent = (m_currentMp3Path.CompareNoCase(mp3Path) == 0);
	bool wasPaused = m_isPaused;
	long savedPosMs = 0;

	if (wasPlayingCurrent) {
		if (m_pMediaSession) {
			IMFClock* pClock = nullptr;
			if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
				IMFPresentationClock* pPresClock = nullptr;
				if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
					MFTIME time100ns = 0;
					if (SUCCEEDED(pPresClock->GetTime(&time100ns))) {
						savedPosMs = static_cast<long>(time100ns / 10000);
					}
					pPresClock->Release();
				}
				pClock->Release();
			}
		}
		CleanupMediaFoundation();
	}

	bool result = false;
	std::ifstream inFile(mp3Path.GetString(), std::ios::binary);
	if (inFile.is_open()) {
		std::vector<unsigned char> fileData((std::istreambuf_iterator<char>(inFile)),
			std::istreambuf_iterator<char>());
		inFile.close();

		if (fileData.size() >= 10) {
			std::vector<unsigned char> preservedFrames;
			size_t audioOffset = 0;

			// Bestehenden ID3v2-Header auslesen und andere Frames (z. B. APIC-Cover, USLT-Lyrics) sichern
			if (fileData[0] == 'I' && fileData[1] == 'D' && fileData[2] == '3') {
				unsigned char verMajor = fileData[3];
				size_t oldTagSize = ((fileData[6] & 0x7F) << 21) |
					((fileData[7] & 0x7F) << 14) |
					((fileData[8] & 0x7F) << 7) |
					(fileData[9] & 0x7F);
				audioOffset = 10 + oldTagSize;
				if (audioOffset > fileData.size()) audioOffset = fileData.size();

				size_t pos = 10;
				while (pos + 10 <= audioOffset && fileData[pos] != 0) {
					std::string fid(reinterpret_cast<char*>(&fileData[pos]), 4);
					size_t fsize = (verMajor == 4)
						? (((fileData[pos + 4] & 0x7F) << 21) | ((fileData[pos + 5] & 0x7F) << 14) | ((fileData[pos + 6] & 0x7F) << 7) | (fileData[pos + 7] & 0x7F))
						: ((static_cast<size_t>(fileData[pos + 4]) << 24) | (static_cast<size_t>(fileData[pos + 5]) << 16) | (static_cast<size_t>(fileData[pos + 6]) << 8) | static_cast<size_t>(fileData[pos + 7]));

					if (fsize == 0 || pos + 10 + fsize > audioOffset) break;

					bool isEditedFrame = (fid == "TIT2" || fid == "TPE1" || fid == "TALB" ||
						fid == "TYER" || fid == "TDRC" || fid == "TCON" ||
						fid == "TRCK" || fid == "TCOM");

					if (!isEditedFrame && verMajor == 3) {
						preservedFrames.insert(preservedFrames.end(), fileData.begin() + pos, fileData.begin() + pos + 10 + fsize);
					}
					pos += 10 + fsize;
				}
			}

			// UTF-16LE ID3v2.3-Text-Frames bauen
			std::vector<unsigned char> newTextFrames;
			auto appendUtf16Frame = [&](const char* frameId4, const CString& text) {
				if (text.IsEmpty()) return;

				std::vector<unsigned char> payload;
				payload.push_back(0x01); // Encoding: UTF-16 mit BOM
				payload.push_back(0xFF);
				payload.push_back(0xFE);

				int len = text.GetLength();
				const wchar_t* wstr = text.GetString();
				for (int i = 0; i < len; ++i) {
					wchar_t ch = wstr[i];
					payload.push_back(static_cast<unsigned char>(ch & 0xFF));
					payload.push_back(static_cast<unsigned char>((ch >> 8) & 0xFF));
				}

				uint32_t fsize = static_cast<uint32_t>(payload.size());
				unsigned char fh[10] = {
					static_cast<unsigned char>(frameId4[0]),
					static_cast<unsigned char>(frameId4[1]),
					static_cast<unsigned char>(frameId4[2]),
					static_cast<unsigned char>(frameId4[3]),
					static_cast<unsigned char>((fsize >> 24) & 0xFF),
					static_cast<unsigned char>((fsize >> 16) & 0xFF),
					static_cast<unsigned char>((fsize >> 8) & 0xFF),
					static_cast<unsigned char>(fsize & 0xFF),
					0x00, 0x00
				};
				newTextFrames.insert(newTextFrames.end(), fh, fh + 10);
				newTextFrames.insert(newTextFrames.end(), payload.begin(), payload.end());
			};

			appendUtf16Frame("TIT2", newTags.title);
			appendUtf16Frame("TPE1", newTags.artist);
			appendUtf16Frame("TALB", newTags.album);
			appendUtf16Frame("TYER", newTags.year);
			appendUtf16Frame("TCON", newTags.genre);
			appendUtf16Frame("TRCK", newTags.track);
			appendUtf16Frame("TCOM", newTags.composer);

			// Neuen ID3v2.3-Block zusammensetzen
			size_t paddingSize = 512;
			uint32_t newTagSize = static_cast<uint32_t>(newTextFrames.size() + preservedFrames.size() + paddingSize);

			unsigned char id3Header[10] = {
				'I', 'D', '3', 0x03, 0x00, 0x00,
				static_cast<unsigned char>((newTagSize >> 21) & 0x7F),
				static_cast<unsigned char>((newTagSize >> 14) & 0x7F),
				static_cast<unsigned char>((newTagSize >> 7) & 0x7F),
				static_cast<unsigned char>(newTagSize & 0x7F)
			};

			std::ofstream outFile(mp3Path.GetString(), std::ios::binary | std::ios::trunc);
			if (outFile.is_open()) {
				outFile.write(reinterpret_cast<char*>(id3Header), 10);
				if (!newTextFrames.empty())   outFile.write(reinterpret_cast<char*>(newTextFrames.data()), newTextFrames.size());
				if (!preservedFrames.empty()) outFile.write(reinterpret_cast<char*>(preservedFrames.data()), preservedFrames.size());

				std::vector<char> padding(paddingSize, 0);
				outFile.write(padding.data(), padding.size());

				if (audioOffset < fileData.size()) {
					outFile.write(reinterpret_cast<char*>(&fileData[audioOffset]), fileData.size() - audioOffset);
				}
				outFile.close();
				result = true;
			}
		}
	}

	// Falls der Song vorher lief -> Wiedergabe nahtlos an derselben Position fortsetzen
	if (wasPlayingCurrent) {
		PlayMp3(mp3Path);
		if (m_pMediaSession && savedPosMs > 0) {
			PROPVARIANT varPos;
			PropVariantInit(&varPos);
			varPos.vt = VT_I8;
			varPos.hVal.QuadPart = static_cast<LONGLONG>(savedPosMs) * 10000;
			m_pMediaSession->Start(&GUID_NULL, &varPos);
			PropVariantClear(&varPos);
		}
		if (wasPaused) {
			OnBnClickedBtnPause();
		}
	}

	return result;
}





void CLyricsPlayerDlg::OnBnClickedBtnSaveId3() {
	// Werte aus den 7 Edit-Feldern auslesen
	Mp3TagInfo tags;
	m_editTitle.GetWindowText(tags.title);
	m_editArtist.GetWindowText(tags.artist);
	m_editAlbum.GetWindowText(tags.album);
	m_editYear.GetWindowText(tags.year);
	m_editGenre.GetWindowText(tags.genre);
	m_editTrack.GetWindowText(tags.track);
	m_editComposer.GetWindowText(tags.composer);

	tags.title.Trim();
	tags.artist.Trim();
	tags.album.Trim();
	tags.year.Trim();
	tags.genre.Trim();
	tags.track.Trim();
	tags.composer.Trim();

	HTREEITEM hSelected = m_treeMusic.GetSelectedItem();
	CString* pSelectedPath = (hSelected != NULL)
		? reinterpret_cast<CString*>(m_treeMusic.GetItemData(hSelected))
		: nullptr;

	auto isSupportedAudio = [&](const CString& f) {
		return IsMp3File(f) || IsFlacFile(f) || IsM4aFile(f) || IsOggFile(f);
	};

	// --- FALL A: Ein ALBUM-Knoten ist im TreeView ausgewählt ---
	if (hSelected != NULL && pSelectedPath == nullptr && m_treeMusic.GetParentItem(hSelected) != NULL) {
		if (tags.title.IsEmpty() && tags.artist.IsEmpty() && tags.album.IsEmpty() &&
			tags.year.IsEmpty() && tags.genre.IsEmpty() && tags.track.IsEmpty() && tags.composer.IsEmpty()) {
			AfxMessageBox(L"Bitte mindestens ein ID3-Feld ausfüllen.", MB_ICONINFORMATION);
			return;
		}

		int answer = AfxMessageBox(L"Sollen alle mp3 Dateien in dem Album geändert werden?", MB_YESNO | MB_ICONQUESTION);
		if (answer != IDYES) {
			return;
		}

		HTREEITEM hArtistItem = m_treeMusic.GetParentItem(hSelected);
		CString treeArtist = m_treeMusic.GetItemText(hArtistItem);
		CString treeAlbum = m_treeMusic.GetItemText(hSelected);

		std::vector<CString> albumAudioFiles;
		std::set<std::wstring> uniquePaths;
		std::set<std::wstring> albumFolders;
		std::error_code ec;
		bool hasAnyMp3 = false;

		// 1. Direkt alle Titel-Einträge (Kindknoten) des ausgewählten Albums im TreeView durchgehen
		HTREEITEM hChild = m_treeMusic.GetChildItem(hSelected);
		while (hChild != NULL) {
			CString* pChildPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hChild));
			if (pChildPath != nullptr && !pChildPath->IsEmpty()) {
				fs::path p(pChildPath->GetString());
				albumFolders.insert(p.parent_path().wstring());

				if (isSupportedAudio(*pChildPath)) {
					if (IsMp3File(*pChildPath)) hasAnyMp3 = true;
					std::wstring key = pChildPath->GetString();
					if (uniquePaths.insert(key).second) {
						albumAudioFiles.push_back(*pChildPath);
					}
				}
			}
			hChild = m_treeMusic.GetNextSiblingItem(hChild);
		}

		// 2. Zusätzlich den Ordner auf der Festplatte nach weiteren Audiodateien durchsuchen
		for (const auto& folderWstr : albumFolders) {
			fs::path folder(folderWstr);
			if (fs::exists(folder, ec) && fs::is_directory(folder, ec)) {
				for (fs::directory_iterator it(folder, ec); it != fs::directory_iterator(); it.increment(ec)) {
					if (ec) { ec.clear(); continue; }
					if (!fs::is_regular_file(it->path(), ec)) continue;

					CString filePath = it->path().c_str();
					if (isSupportedAudio(filePath)) {
						if (IsMp3File(filePath)) hasAnyMp3 = true;
						std::wstring key = filePath.GetString();
						if (uniquePaths.insert(key).second) {
							albumAudioFiles.push_back(filePath);
						}
					}
				}
			}
		}

		if (albumAudioFiles.empty()) {
			AfxMessageBox(L"Keine Audiodateien in diesem Album-Ordner gefunden.", MB_ICONINFORMATION);
			return;
		}

		// Hinweis anzeigen, falls keine MP3s enthalten sind, aber trotzdem weiterschreiben
		if (!hasAnyMp3) {
			AfxMessageBox(L"Album enthält keine MP3-Dateien (sondern M4A/FLAC/OGG).", MB_ICONINFORMATION);
		}

		// Falls gerade noch ein Song geöffnet ist -> Media Foundation sicher freigeben
		CleanupMediaFoundation();

		int total = static_cast<int>(albumAudioFiles.size());

		CScanProgressDlg progressDlg(this);
		progressDlg.Create(IDD_SCAN_DIALOG, this);
		progressDlg.SetStatusText(L"Ändere Album ID3 Tags");
		progressDlg.SetTotalFiles(total);
		progressDlg.CenterWindow(this);
		progressDlg.ShowWindow(SW_SHOW);
		progressDlg.UpdateWindow();

		BeginWaitCursor();

		sqlite3* db = nullptr;
		bool dbOpen = (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK);
		if (dbOpen) sqlite3_exec(db, "BEGIN TRANSACTION;", NULL, NULL, NULL);

		int updatedCount = 0;
		for (int i = 0; i < total; ++i) {
			const CString& audioPath = albumAudioFiles[i];

			bool fileWritten = UpdateNonEmptyAudioTagsInFile(audioPath, tags);
			if (fileWritten || IsOggFile(audioPath)) {
				updatedCount++;

				// SQLite-Datenbank aktuell halten
				if (dbOpen) {
					std::string uPath = ToUtf8(audioPath);
					if (!tags.artist.IsEmpty()) {
						sqlite3_stmt* s = nullptr;
						if (sqlite3_prepare_v2(db, "UPDATE Tracks SET Artist = ? WHERE FilePath = ?;", -1, &s, NULL) == SQLITE_OK) {
							std::string val = ToUtf8(tags.artist);
							sqlite3_bind_text(s, 1, val.c_str(), -1, SQLITE_TRANSIENT);
							sqlite3_bind_text(s, 2, uPath.c_str(), -1, SQLITE_TRANSIENT);
							sqlite3_step(s);
							sqlite3_finalize(s);
						}
					}
					if (!tags.album.IsEmpty()) {
						sqlite3_stmt* s = nullptr;
						if (sqlite3_prepare_v2(db, "UPDATE Tracks SET Album = ? WHERE FilePath = ?;", -1, &s, NULL) == SQLITE_OK) {
							std::string val = ToUtf8(tags.album);
							sqlite3_bind_text(s, 1, val.c_str(), -1, SQLITE_TRANSIENT);
							sqlite3_bind_text(s, 2, uPath.c_str(), -1, SQLITE_TRANSIENT);
							sqlite3_step(s);
							sqlite3_finalize(s);
						}
					}
					if (!tags.title.IsEmpty()) {
						sqlite3_stmt* s = nullptr;
						if (sqlite3_prepare_v2(db, "UPDATE Tracks SET Title = ? WHERE FilePath = ?;", -1, &s, NULL) == SQLITE_OK) {
							std::string val = ToUtf8(tags.title);
							sqlite3_bind_text(s, 1, val.c_str(), -1, SQLITE_TRANSIENT);
							sqlite3_bind_text(s, 2, uPath.c_str(), -1, SQLITE_TRANSIENT);
							sqlite3_step(s);
							sqlite3_finalize(s);
						}
					}
				}
			}

			progressDlg.UpdateProgress(i + 1, total);
			MSG msg;
			while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}

		if (dbOpen) {
			sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
			sqlite3_close(db);
		}

		progressDlg.DestroyWindow();
		EndWaitCursor();

		// Zweig im TreeView ab dem Interpreten neu aufbauen
		CString finalAlbumName = !tags.album.IsEmpty() ? tags.album : treeAlbum;
		RefreshArtistBranchInTree(treeArtist, finalAlbumName);
		if (!tags.artist.IsEmpty() && tags.artist.CompareNoCase(treeArtist) != 0) {
			RefreshArtistBranchInTree(tags.artist, finalAlbumName);
		}

		CString infoMsg;
		infoMsg.Format(L"Tags wurden in %d von %d Audiodatei(en) aktualisiert.", updatedCount, total);
		AfxMessageBox(infoMsg, MB_ICONINFORMATION);
		return;
	}

	// --- FALL B: Ein einzelner TITEL wird bearbeitet ---
	CString targetFile = m_currentMp3Path;
	HTREEITEM hItem = m_hPlayingItem;

	if (targetFile.IsEmpty() && pSelectedPath != nullptr) {
		targetFile = *pSelectedPath;
		hItem = hSelected;
	}

	if (targetFile.IsEmpty()) {
		AfxMessageBox(L"Bitte zuerst einen Titel oder ein Album auswählen.", MB_ICONINFORMATION);
		return;
	}

	if (!isSupportedAudio(targetFile)) {
		AfxMessageBox(L"Dieses Dateiformat wird zum Schreiben von Tags nicht unterstützt.", MB_ICONINFORMATION);
		return;
	}

	if (!IsMp3File(targetFile)) {
		AfxMessageBox(L"Album enthält keine MP3-Dateien (sondern M4A/FLAC/OGG).", MB_ICONINFORMATION);
	}

	BeginWaitCursor();
	bool ok = WriteAudioTagsToFile(targetFile, tags);
	EndWaitCursor();

	if (ok || IsOggFile(targetFile)) {
		CString oldArtist;
		if (hItem != NULL) {
			HTREEITEM hOldAlbum = m_treeMusic.GetParentItem(hItem);
			if (hOldAlbum != NULL) {
				HTREEITEM hOldArtist = m_treeMusic.GetParentItem(hOldAlbum);
				if (hOldArtist != NULL) {
					oldArtist = m_treeMusic.GetItemText(hOldArtist);
				}
			}
		}

		sqlite3* db = nullptr;
		if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
			std::string uPath = ToUtf8(targetFile);
			if (!tags.title.IsEmpty()) {
				sqlite3_stmt* stmt = nullptr;
				if (sqlite3_prepare_v2(db, "UPDATE Tracks SET Title = ? WHERE FilePath = ?;", -1, &stmt, NULL) == SQLITE_OK) {
					std::string val = ToUtf8(tags.title);
					sqlite3_bind_text(stmt, 1, val.c_str(), -1, SQLITE_TRANSIENT);
					sqlite3_bind_text(stmt, 2, uPath.c_str(), -1, SQLITE_TRANSIENT);
					sqlite3_step(stmt);
					sqlite3_finalize(stmt);
				}
			}
			if (!tags.artist.IsEmpty()) {
				sqlite3_stmt* stmt = nullptr;
				if (sqlite3_prepare_v2(db, "UPDATE Tracks SET Artist = ? WHERE FilePath = ?;", -1, &stmt, NULL) == SQLITE_OK) {
					std::string val = ToUtf8(tags.artist);
					sqlite3_bind_text(stmt, 1, val.c_str(), -1, SQLITE_TRANSIENT);
					sqlite3_bind_text(stmt, 2, uPath.c_str(), -1, SQLITE_TRANSIENT);
					sqlite3_step(stmt);
					sqlite3_finalize(stmt);
				}
			}
			if (!tags.album.IsEmpty()) {
				sqlite3_stmt* stmt = nullptr;
				if (sqlite3_prepare_v2(db, "UPDATE Tracks SET Album = ? WHERE FilePath = ?;", -1, &stmt, NULL) == SQLITE_OK) {
					std::string val = ToUtf8(tags.album);
					sqlite3_bind_text(stmt, 1, val.c_str(), -1, SQLITE_TRANSIENT);
					sqlite3_bind_text(stmt, 2, uPath.c_str(), -1, SQLITE_TRANSIENT);
					sqlite3_step(stmt);
					sqlite3_finalize(stmt);
				}
			}
			sqlite3_close(db);
		}
		// Zweig im TreeView ab dem Interpreten neu aufbauen
		if (!oldArtist.IsEmpty()) {
			RefreshArtistBranchInTree(oldArtist, tags.album, targetFile);
		}
		if (!tags.artist.IsEmpty() && tags.artist.CompareNoCase(oldArtist) != 0) {
			RefreshArtistBranchInTree(tags.artist, tags.album, targetFile);
		}
		AfxMessageBox(L"Tags wurden erfolgreich gespeichert.", MB_ICONINFORMATION);
	}
	else {
		AfxMessageBox(L"Fehler beim Speichern der Tags (Datei evtl. schreibgeschützt).", MB_ICONERROR);
	}
}






bool CLyricsPlayerDlg::IsMp3File(const CString& filePath) {
	fs::path p(filePath.GetString());
	std::wstring ext = p.extension().wstring();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
	return (ext == L".mp3");
}

bool CLyricsPlayerDlg::IsFlacFile(const CString& filePath) {
	fs::path p(filePath.GetString());
	std::wstring ext = p.extension().wstring();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
	return (ext == L".flac");
}

bool CLyricsPlayerDlg::IsOggFile(const CString& filePath) {
	fs::path p(filePath.GetString());
	std::wstring ext = p.extension().wstring();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
	return (ext == L".ogg");
}

bool CLyricsPlayerDlg::IsM4aFile(const CString& filePath) {
	fs::path p(filePath.GetString());
	std::wstring ext = p.extension().wstring();
	std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
	return (ext == L".m4a");
}

Mp3TagInfo CLyricsPlayerDlg::ReadAudioTags(const CString& filePath) {
	if (IsFlacFile(filePath)) return ReadFlacTags(filePath);
	if (IsOggFile(filePath))  return ReadOggTags(filePath);
	if (IsM4aFile(filePath))  return ReadM4aTags(filePath);
	return ReadId3Tags(filePath);
}


Mp3TagInfo CLyricsPlayerDlg::ReadFlacTags(const CString& flacPath) {
	Mp3TagInfo info;
	std::ifstream file(flacPath.GetString(), std::ios::binary);
	if (!file.is_open()) return info;

	char magic[4] = { 0 };
	file.read(magic, 4);
	if (file.gcount() != 4 || strncmp(magic, "fLaC", 4) != 0) return info;

	bool isLastBlock = false;
	while (!isLastBlock && file.good()) {
		unsigned char blockHeader[4] = { 0 };
		file.read(reinterpret_cast<char*>(blockHeader), 4);
		if (file.gcount() < 4) break;

		isLastBlock = (blockHeader[0] & 0x80) != 0;
		unsigned char blockType = blockHeader[0] & 0x7F;
		uint32_t blockSize = (static_cast<uint32_t>(blockHeader[1]) << 16) |
			(static_cast<uint32_t>(blockHeader[2]) << 8) |
			static_cast<uint32_t>(blockHeader[3]);

		if (blockSize == 0) continue;

		// Blocktyp 4 = VORBIS_COMMENT (UTF-8 Key=Value Paare)
		if (blockType == 4) {
			std::vector<unsigned char> buf(blockSize);
			file.read(reinterpret_cast<char*>(buf.data()), blockSize);
			if (static_cast<uint32_t>(file.gcount()) < blockSize || blockSize < 8) break;

			size_t pos = 0;
			uint32_t vendorLen = buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
			pos += 4 + vendorLen;
			if (pos + 4 > blockSize) continue;

			uint32_t commentCount = buf[pos] | (buf[pos + 1] << 8) | (buf[pos + 2] << 16) | (buf[pos + 3] << 24);
			pos += 4;

			for (uint32_t i = 0; i < commentCount && pos + 4 <= blockSize; ++i) {
				uint32_t len = buf[pos] | (buf[pos + 1] << 8) | (buf[pos + 2] << 16) | (buf[pos + 3] << 24);
				pos += 4;
				if (pos + len > blockSize) break;

				std::string comment(reinterpret_cast<char*>(&buf[pos]), len);
				pos += len;

				size_t eqPos = comment.find('=');
				if (eqPos != std::string::npos) {
					std::string key = comment.substr(0, eqPos);
					std::transform(key.begin(), key.end(), key.begin(), ::toupper);
					CString val = FromUtf8(comment.substr(eqPos + 1).c_str());

					if (key == "TITLE") info.title = val;
					else if (key == "ARTIST") info.artist = val;
					else if (key == "ALBUM") info.album = val;
					else if (key == "DATE" || key == "YEAR") info.year = (val.GetLength() >= 4) ? val.Left(4) : val;
					else if (key == "GENRE") info.genre = val;
					else if (key == "TRACKNUMBER") info.track = val;
					else if (key == "COMPOSER") info.composer = val;
					else if (key == "LYRICS" || key == "UNSYNCEDLYRICS") info.lyrics = val;
				}
			}
		}
		// Blocktyp 6 = PICTURE (eingebettetes Cover)
		else if (blockType == 6 && info.coverData.empty()) {
			std::vector<unsigned char> buf(blockSize);
			file.read(reinterpret_cast<char*>(buf.data()), blockSize);
			if (static_cast<uint32_t>(file.gcount()) < blockSize || blockSize < 32) break;

			size_t pos = 4; // PictureType (4 Bytes) überspringen
			uint32_t mimeLen = (buf[pos] << 24) | (buf[pos + 1] << 16) | (buf[pos + 2] << 8) | buf[pos + 3];
			pos += 4 + mimeLen;
			if (pos + 4 > blockSize) continue;

			uint32_t descLen = (buf[pos] << 24) | (buf[pos + 1] << 16) | (buf[pos + 2] << 8) | buf[pos + 3];
			pos += 4 + descLen + 16; // Beschreibung + Width/Height/Depth/Colors (16 Bytes) überspringen
			if (pos + 4 > blockSize) continue;

			uint32_t dataLen = (buf[pos] << 24) | (buf[pos + 1] << 16) | (buf[pos + 2] << 8) | buf[pos + 3];
			pos += 4;
			if (pos + dataLen <= blockSize) {
				info.coverData.assign(buf.begin() + pos, buf.begin() + pos + dataLen);
			}
		}
		else {
			file.seekg(blockSize, std::ios::cur);
		}
	}

	return info;
}


Mp3TagInfo CLyricsPlayerDlg::ReadOggTags(const CString& oggPath) {
	Mp3TagInfo info;
	std::ifstream file(oggPath.GetString(), std::ios::binary);
	if (!file.is_open()) return info;

	// Erste 64 KB einlesen (reicht für den Vorbis-Comment-Header)
	std::vector<unsigned char> buf(65536);
	file.read(reinterpret_cast<char*>(buf.data()), buf.size());
	size_t bytesRead = static_cast<size_t>(file.gcount());
	file.close();

	if (bytesRead < 32) return info;

	// Nach "\x03vorbis" suchen (Start des Comment-Headers)
	const unsigned char sig[7] = { 0x03, 'v', 'o', 'r', 'b', 'i', 's' };
	auto it = std::search(buf.begin(), buf.begin() + bytesRead, sig, sig + 7);
	if (it == buf.begin() + bytesRead) return info;

	size_t pos = std::distance(buf.begin(), it) + 7;
	if (pos + 4 > bytesRead) return info;

	// Vendor-String überspringen
	uint32_t vendorLen = buf[pos] | (buf[pos + 1] << 8) | (buf[pos + 2] << 16) | (buf[pos + 3] << 24);
	pos += 4 + vendorLen;
	if (pos + 4 > bytesRead) return info;

	uint32_t commentCount = buf[pos] | (buf[pos + 1] << 8) | (buf[pos + 2] << 16) | (buf[pos + 3] << 24);
	pos += 4;

	for (uint32_t i = 0; i < commentCount && pos + 4 <= bytesRead; ++i) {
		uint32_t len = buf[pos] | (buf[pos + 1] << 8) | (buf[pos + 2] << 16) | (buf[pos + 3] << 24);
		pos += 4;
		if (pos + len > bytesRead) break;

		std::string comment(reinterpret_cast<char*>(&buf[pos]), len);
		pos += len;

		size_t eqPos = comment.find('=');
		if (eqPos != std::string::npos) {
			std::string key = comment.substr(0, eqPos);
			std::transform(key.begin(), key.end(), key.begin(), ::toupper);
			CString val = FromUtf8(comment.substr(eqPos + 1).c_str());

			if (key == "TITLE") info.title = val;
			else if (key == "ARTIST") info.artist = val;
			else if (key == "ALBUM") info.album = val;
			else if (key == "DATE" || key == "YEAR") info.year = (val.GetLength() >= 4) ? val.Left(4) : val;
			else if (key == "GENRE") info.genre = val;
			else if (key == "TRACKNUMBER") info.track = val;
			else if (key == "COMPOSER") info.composer = val;
			else if (key == "LYRICS" || key == "UNSYNCEDLYRICS") info.lyrics = val;
		}
	}

	return info;
}



Mp3TagInfo CLyricsPlayerDlg::ReadM4aTags(const CString& m4aPath) {
	Mp3TagInfo info;
	std::ifstream file(m4aPath.GetString(), std::ios::binary);
	if (!file.is_open()) return info;

	file.seekg(0, std::ios::end);
	size_t fileSize = static_cast<size_t>(file.tellg());
	file.seekg(0, std::ios::beg);

	auto readU32BE = [&](size_t offset) -> uint32_t {
		unsigned char b[4] = { 0 };
		file.seekg(offset, std::ios::beg);
		file.read(reinterpret_cast<char*>(b), 4);
		return (static_cast<uint32_t>(b[0]) << 24) | (static_cast<uint32_t>(b[1]) << 16) |
			(static_cast<uint32_t>(b[2]) << 8) | static_cast<uint32_t>(b[3]);
	};

	auto readFourCC = [&](size_t offset) -> std::string {
		char id[4] = { 0 };
		file.seekg(offset, std::ios::beg);
		file.read(id, 4);
		return std::string(id, 4);
	};

	// Hilfsfunktion zum Suchen eines Container-Atoms innerhalb [start, end)
	auto findAtom = [&](size_t start, size_t end, const char* target, size_t& outStart, size_t& outEnd) -> bool {
		size_t pos = start;
		while (pos + 8 <= end) {
			uint32_t size = readU32BE(pos);
			if (size < 8 || pos + size > end) break;
			std::string name = readFourCC(pos + 4);
			if (name == target) {
				outStart = pos + 8;
				outEnd = pos + size;
				return true;
			}
			pos += size;
		}
		return false;
	};

	size_t s1, e1, s2, e2, s3, e3, s4, e4;
	if (!findAtom(0, fileSize, "moov", s1, e1)) return info;
	if (!findAtom(s1, e1, "udta", s2, e2)) return info;
	if (!findAtom(s2, e2, "meta", s3, e3)) return info;
	s3 += 4; // 'meta' hat einen 4-Byte Version/Flags-Header
	if (!findAtom(s3, e3, "ilst", s4, e4)) return info;

	// Alle Tag-Einträge innerhalb 'ilst' durchlaufen
	size_t pos = s4;
	while (pos + 8 <= e4) {
		uint32_t itemSize = readU32BE(pos);
		if (itemSize < 16 || pos + itemSize > e4) break;
		std::string itemName = readFourCC(pos + 4);

		// Inneres 'data'-Atom suchen
		size_t dataStart = 0, dataEnd = 0;
		if (findAtom(pos + 8, pos + itemSize, "data", dataStart, dataEnd) && dataStart + 8 <= dataEnd) {
			uint32_t dataType = readU32BE(dataStart); // 1 = UTF-8 Text, 13 = JPEG, 14 = PNG
			size_t payloadPos = dataStart + 8;
			size_t payloadLen = dataEnd - payloadPos;

			if (payloadLen > 0 && payloadLen < 10 * 1024 * 1024) {
				std::vector<unsigned char> payload(payloadLen);
				file.seekg(payloadPos, std::ios::beg);
				file.read(reinterpret_cast<char*>(payload.data()), payloadLen);

				if (itemName == "covr" && info.coverData.empty()) {
					info.coverData = std::move(payload);
				}
				else if (itemName == "trkn" && payload.size() >= 4) {
					int trackNum = (payload[2] << 8) | payload[3];
					if (trackNum > 0) info.track.Format(L"%d", trackNum);
				}
				else if (dataType == 1) {
					std::string utf8Val(reinterpret_cast<char*>(payload.data()), payload.size());
					CString val = FromUtf8(utf8Val.c_str());

					// '\xA9' entspricht dem Copyright-Symbol '©' in ISO-8859-1 Atom-Namen
					if (itemName == "\xA9" "nam") info.title = val;
					else if (itemName == "\xA9" "ART") info.artist = val;
					else if (itemName == "\xA9" "alb") info.album = val;
					else if (itemName == "\xA9" "day") info.year = (val.GetLength() >= 4) ? val.Left(4) : val;
					else if (itemName == "\xA9" "gen") info.genre = val;
					else if (itemName == "\xA9" "wrt") info.composer = val;
					else if (itemName == "\xA9" "lyr") info.lyrics = val;

				}
			}
		}
		pos += itemSize;
	}

	return info;
}






bool CLyricsPlayerDlg::UpdateNonEmptyId3TagsInMp3(const CString& mp3Path, const Mp3TagInfo& partialTags) {
	if (!IsMp3File(mp3Path)) return false;

	std::ifstream inFile(mp3Path.GetString(), std::ios::binary);
	if (!inFile.is_open()) return false;

	std::vector<unsigned char> fileData((std::istreambuf_iterator<char>(inFile)),
		std::istreambuf_iterator<char>());
	inFile.close();
	if (fileData.size() < 10) return false;

	std::vector<unsigned char> preservedFrames;
	size_t audioOffset = 0;

	if (fileData[0] == 'I' && fileData[1] == 'D' && fileData[2] == '3') {
		unsigned char verMajor = fileData[3];
		size_t oldTagSize = ((fileData[6] & 0x7F) << 21) |
			((fileData[7] & 0x7F) << 14) |
			((fileData[8] & 0x7F) << 7) |
			(fileData[9] & 0x7F);
		audioOffset = 10 + oldTagSize;
		if (audioOffset > fileData.size()) audioOffset = fileData.size();

		size_t pos = 10;
		while (pos + 10 <= audioOffset && fileData[pos] != 0) {
			std::string fid(reinterpret_cast<char*>(&fileData[pos]), 4);
			size_t fsize = (verMajor == 4)
				? (((fileData[pos + 4] & 0x7F) << 21) | ((fileData[pos + 5] & 0x7F) << 14) | ((fileData[pos + 6] & 0x7F) << 7) | (fileData[pos + 7] & 0x7F))
				: ((static_cast<size_t>(fileData[pos + 4]) << 24) | (static_cast<size_t>(fileData[pos + 5]) << 16) | (static_cast<size_t>(fileData[pos + 6]) << 8) | static_cast<size_t>(fileData[pos + 7]));

			if (fsize == 0 || pos + 10 + fsize > audioOffset) break;

			// Nur dann alten Frame verwerfen, wenn ein neuer, NICHT-LEERER Wert dafür eingegeben wurde!
			bool replaceFrame =
				(fid == "TIT2" && !partialTags.title.IsEmpty()) ||
				(fid == "TPE1" && !partialTags.artist.IsEmpty()) ||
				(fid == "TALB" && !partialTags.album.IsEmpty()) ||
				((fid == "TYER" || fid == "TDRC") && !partialTags.year.IsEmpty()) ||
				(fid == "TCON" && !partialTags.genre.IsEmpty()) ||
				(fid == "TRCK" && !partialTags.track.IsEmpty()) ||
				(fid == "TCOM" && !partialTags.composer.IsEmpty());

			if (!replaceFrame && verMajor == 3) {
				preservedFrames.insert(preservedFrames.end(), fileData.begin() + pos, fileData.begin() + pos + 10 + fsize);
			}
			pos += 10 + fsize;
		}
	}

	std::vector<unsigned char> newTextFrames;
	auto appendUtf16Frame = [&](const char* frameId4, const CString& text) {
		if (text.IsEmpty()) return; // Leere Felder werden komplett ignoriert!

		std::vector<unsigned char> payload;
		payload.push_back(0x01); // UTF-16LE mit BOM
		payload.push_back(0xFF);
		payload.push_back(0xFE);

		int len = text.GetLength();
		const wchar_t* wstr = text.GetString();
		for (int i = 0; i < len; ++i) {
			wchar_t ch = wstr[i];
			payload.push_back(static_cast<unsigned char>(ch & 0xFF));
			payload.push_back(static_cast<unsigned char>((ch >> 8) & 0xFF));
		}

		uint32_t fsize = static_cast<uint32_t>(payload.size());
		unsigned char fh[10] = {
			static_cast<unsigned char>(frameId4[0]),
			static_cast<unsigned char>(frameId4[1]),
			static_cast<unsigned char>(frameId4[2]),
			static_cast<unsigned char>(frameId4[3]),
			static_cast<unsigned char>((fsize >> 24) & 0xFF),
			static_cast<unsigned char>((fsize >> 16) & 0xFF),
			static_cast<unsigned char>((fsize >> 8) & 0xFF),
			static_cast<unsigned char>(fsize & 0xFF),
			0x00, 0x00
		};
		newTextFrames.insert(newTextFrames.end(), fh, fh + 10);
		newTextFrames.insert(newTextFrames.end(), payload.begin(), payload.end());
	};

	appendUtf16Frame("TIT2", partialTags.title);
	appendUtf16Frame("TPE1", partialTags.artist);
	appendUtf16Frame("TALB", partialTags.album);
	appendUtf16Frame("TYER", partialTags.year);
	appendUtf16Frame("TCON", partialTags.genre);
	appendUtf16Frame("TRCK", partialTags.track);
	appendUtf16Frame("TCOM", partialTags.composer);

	size_t paddingSize = 512;
	uint32_t newTagSize = static_cast<uint32_t>(newTextFrames.size() + preservedFrames.size() + paddingSize);

	unsigned char id3Header[10] = {
		'I', 'D', '3', 0x03, 0x00, 0x00,
		static_cast<unsigned char>((newTagSize >> 21) & 0x7F),
		static_cast<unsigned char>((newTagSize >> 14) & 0x7F),
		static_cast<unsigned char>((newTagSize >> 7) & 0x7F),
		static_cast<unsigned char>(newTagSize & 0x7F)
	};

	std::ofstream outFile(mp3Path.GetString(), std::ios::binary | std::ios::trunc);
	if (!outFile.is_open()) return false;

	outFile.write(reinterpret_cast<char*>(id3Header), 10);
	if (!newTextFrames.empty())   outFile.write(reinterpret_cast<char*>(newTextFrames.data()), newTextFrames.size());
	if (!preservedFrames.empty()) outFile.write(reinterpret_cast<char*>(preservedFrames.data()), preservedFrames.size());

	std::vector<char> padding(paddingSize, 0);
	outFile.write(padding.data(), padding.size());

	if (audioOffset < fileData.size()) {
		outFile.write(reinterpret_cast<char*>(&fileData[audioOffset]), fileData.size() - audioOffset);
	}
	outFile.close();
	return true;
}





void CLyricsPlayerDlg::OnCreateM3u() {
	HTREEITEM hAlbum = m_hContextTreeItem;
	m_hContextTreeItem = NULL;

	// Sicherstellen, dass es wirklich ein Album-Knoten ist
	if (hAlbum == NULL || m_treeMusic.GetParentItem(hAlbum) == NULL || m_treeMusic.GetItemData(hAlbum) != NULL) {
		return;
	}

	// Alle Titel-Dateipfade des Albums sammeln
	std::vector<fs::path> trackPaths;
	HTREEITEM hChild = m_treeMusic.GetChildItem(hAlbum);
	while (hChild != NULL) {
		CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hChild));
		if (pTrackPath != nullptr && !pTrackPath->IsEmpty()) {
			trackPaths.push_back(fs::path(pTrackPath->GetString()));
		}
		hChild = m_treeMusic.GetNextSiblingItem(hChild);
	}

	if (trackPaths.empty()) {
		AfxMessageBox(L"Keine Audiodateien in diesem Album gefunden.", MB_ICONINFORMATION);
		return;
	}

	// Zielpfad der .m3u-Datei bestimmen (im Album-Ordner, benannt nach dem Album)
	fs::path albumFolder = trackPaths[0].parent_path();
	CString albumName = m_treeMusic.GetItemText(hAlbum);
	albumName.Trim();

	// Ungültige Dateinamen-Zeichen im Albumnamen bereinigen
	const wchar_t* invalidChars = L"\\/:*?\"<>|";
	for (int i = 0; invalidChars[i] != 0; ++i) {
		albumName.Replace(invalidChars[i], L'_');
	}
	if (albumName.IsEmpty()) albumName = L"Playlist";

	fs::path m3uPath = albumFolder / (std::wstring(albumName.GetString()) + L".m3u");

	// Prüfen, ob die .m3u-Datei bereits existiert -> Sicherheitsabfrage Ja/Nein
	std::error_code ec;
	if (fs::exists(m3uPath, ec)) {
		int res = AfxMessageBox(L"Soll die m3u Datei überschrieben werden?", MB_YESNO | MB_ICONQUESTION);
		if (res != IDYES) {
			return; // Bei Nein abbrechen
		}
	}

	// .m3u-Playlist im UTF-8-Format schreiben
	std::ofstream outFile(m3uPath.c_str(), std::ios::binary | std::ios::trunc);
	if (!outFile.is_open()) {
		AfxMessageBox(L"Die m3u Datei konnte nicht gespeichert werden.", MB_ICONERROR);
		return;
	}

	outFile << "#EXTM3U\r\n";
	for (size_t i = 0; i < trackPaths.size(); ++i) {
		// Relativen Dateinamen verwenden, falls die Datei im selben Album-Ordner liegt
		CString entryName = (trackPaths[i].parent_path() == albumFolder)
			? CString(trackPaths[i].filename().c_str())
			: CString(trackPaths[i].c_str());

		std::string utf8Line = ToUtf8(entryName);
		outFile.write(utf8Line.data(), utf8Line.size());
		outFile << "\r\n";
	}
	outFile.close();

	CString successMsg;
	successMsg.Format(L"Playlist wurde erfolgreich erstellt:\n%s", m3uPath.c_str());
	AfxMessageBox(successMsg, MB_ICONINFORMATION);
}






bool CLyricsPlayerDlg::WriteAudioTagsToFile(const CString& filePath, const Mp3TagInfo& newTags) {
	if (IsMp3File(filePath))  return WriteId3TagsToMp3(filePath, newTags);
	if (IsFlacFile(filePath)) return WriteFlacTagsToFile(filePath, newTags, false);
	if (IsM4aFile(filePath))  return WriteM4aTagsToFile(filePath, newTags, false);
	return false;
}

bool CLyricsPlayerDlg::UpdateNonEmptyAudioTagsInFile(const CString& filePath, const Mp3TagInfo& partialTags) {
	if (IsMp3File(filePath))  return UpdateNonEmptyId3TagsInMp3(filePath, partialTags);
	if (IsFlacFile(filePath)) return WriteFlacTagsToFile(filePath, partialTags, true);
	if (IsM4aFile(filePath))  return WriteM4aTagsToFile(filePath, partialTags, true);
	return false;
}




bool CLyricsPlayerDlg::WriteFlacTagsToFile(const CString& flacPath, const Mp3TagInfo& tags, bool onlyNonEmpty) {
	if (!IsFlacFile(flacPath)) return false;

	// Laufenden Wellenform-Thread stoppen, damit kein IMFSourceReader die Datei blockiert
	InterlockedIncrement(&m_waveGenerationId);

	bool wasPlayingCurrent = (m_currentMp3Path.CompareNoCase(flacPath) == 0);
	bool wasPaused = m_isPaused;
	long savedPosMs = 0;

	if (wasPlayingCurrent) {
		if (m_pMediaSession) {
			IMFClock* pClock = nullptr;
			if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
				IMFPresentationClock* pPresClock = nullptr;
				if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
					MFTIME time100ns = 0;
					if (SUCCEEDED(pPresClock->GetTime(&time100ns))) savedPosMs = static_cast<long>(time100ns / 10000);
					pPresClock->Release();
				}
				pClock->Release();
			}
		}
		CleanupMediaFoundation();
	}

	bool result = false;
	std::ifstream inFile(flacPath.GetString(), std::ios::binary | std::ios::ate);
	if (inFile.is_open()) {
		std::streamsize fileSize = inFile.tellg();
		inFile.seekg(0, std::ios::beg);

		std::vector<unsigned char> fileData;
		bool readOk = false;
		if (fileSize >= 8) {
			fileData.resize(static_cast<size_t>(fileSize));
			if (inFile.read(reinterpret_cast<char*>(fileData.data()), fileSize)) {
				readOk = true;
			}
		}
		inFile.close();

		if (readOk && strncmp(reinterpret_cast<char*>(fileData.data()), "fLaC", 4) == 0) {
			std::string vendorStr = "reference libFLAC 1.3.2";
			std::vector<std::pair<std::string, std::string>> comments;
			std::vector<std::pair<unsigned char, std::vector<unsigned char>>> otherBlocks;

			size_t pos = 4;
			bool isLast = false;
			while (!isLast && pos + 4 <= fileData.size()) {
				isLast = (fileData[pos] & 0x80) != 0;
				unsigned char bType = fileData[pos] & 0x7F;
				uint32_t bSize = (static_cast<uint32_t>(fileData[pos + 1]) << 16) |
					(static_cast<uint32_t>(fileData[pos + 2]) << 8) |
					static_cast<uint32_t>(fileData[pos + 3]);
				pos += 4;
				if (pos + bSize > fileData.size()) break;

				if (bType == 4 && bSize >= 8) {
					size_t cPos = pos;
					uint32_t vLen = fileData[cPos] | (fileData[cPos + 1] << 8) | (fileData[cPos + 2] << 16) | (fileData[cPos + 3] << 24);
					cPos += 4;
					if (cPos + vLen + 4 <= pos + bSize) {
						vendorStr.assign(reinterpret_cast<char*>(&fileData[cPos]), vLen);
						cPos += vLen;
						uint32_t count = fileData[cPos] | (fileData[cPos + 1] << 8) | (fileData[cPos + 2] << 16) | (fileData[cPos + 3] << 24);
						cPos += 4;
						for (uint32_t i = 0; i < count && cPos + 4 <= pos + bSize; ++i) {
							uint32_t len = fileData[cPos] | (fileData[cPos + 1] << 8) | (fileData[cPos + 2] << 16) | (fileData[cPos + 3] << 24);
							cPos += 4;
							if (cPos + len > pos + bSize) break;
							std::string entry(reinterpret_cast<char*>(&fileData[cPos]), len);
							cPos += len;

							size_t eq = entry.find('=');
							if (eq != std::string::npos) {
								std::string k = entry.substr(0, eq);
								std::string kUpper = k;
								for (size_t c = 0; c < kUpper.size(); ++c) {
									if (kUpper[c] >= 'a' && kUpper[c] <= 'z') kUpper[c] -= 32;
								}

								bool isEditedKey = (kUpper == "TITLE" || kUpper == "ARTIST" || kUpper == "ALBUM" ||
									kUpper == "DATE" || kUpper == "YEAR" || kUpper == "GENRE" ||
									kUpper == "TRACKNUMBER" || kUpper == "COMPOSER");

								bool keepExisting = false;
								if (!isEditedKey) {
									keepExisting = true;
								}
								else if (onlyNonEmpty) {
									if (kUpper == "TITLE" && tags.title.IsEmpty()) keepExisting = true;
									else if (kUpper == "ARTIST" && tags.artist.IsEmpty()) keepExisting = true;
									else if (kUpper == "ALBUM" && tags.album.IsEmpty()) keepExisting = true;
									else if ((kUpper == "DATE" || kUpper == "YEAR") && tags.year.IsEmpty()) keepExisting = true;
									else if (kUpper == "GENRE" && tags.genre.IsEmpty()) keepExisting = true;
									else if (kUpper == "TRACKNUMBER" && tags.track.IsEmpty()) keepExisting = true;
									else if (kUpper == "COMPOSER" && tags.composer.IsEmpty()) keepExisting = true;
								}

								if (keepExisting) {
									comments.push_back(std::make_pair(k, entry.substr(eq + 1)));
								}
							}
						}
					}
				}
				else if (bType != 1) {
					std::vector<unsigned char> bData(fileData.begin() + pos, fileData.begin() + pos + bSize);
					otherBlocks.push_back(std::make_pair(bType, bData));
				}
				pos += bSize;
			}
			size_t audioOffset = pos;

			auto addTag = [&](const char* key, const CString& val) {
				if (!val.IsEmpty()) {
					comments.push_back(std::make_pair(std::string(key), ToUtf8(val)));
				}
			};
			addTag("TITLE", tags.title);
			addTag("ARTIST", tags.artist);
			addTag("ALBUM", tags.album);
			addTag("DATE", tags.year);
			addTag("GENRE", tags.genre);
			addTag("TRACKNUMBER", tags.track);
			addTag("COMPOSER", tags.composer);

			std::vector<unsigned char> vcPayload;
			auto appendU32LE = [&](uint32_t v) {
				vcPayload.push_back(static_cast<unsigned char>(v & 0xFF));
				vcPayload.push_back(static_cast<unsigned char>((v >> 8) & 0xFF));
				vcPayload.push_back(static_cast<unsigned char>((v >> 16) & 0xFF));
				vcPayload.push_back(static_cast<unsigned char>((v >> 24) & 0xFF));
			};

			appendU32LE(static_cast<uint32_t>(vendorStr.size()));
			vcPayload.insert(vcPayload.end(), vendorStr.begin(), vendorStr.end());
			appendU32LE(static_cast<uint32_t>(comments.size()));
			for (size_t i = 0; i < comments.size(); ++i) {
				std::string pairStr = comments[i].first + "=" + comments[i].second;
				appendU32LE(static_cast<uint32_t>(pairStr.size()));
				vcPayload.insert(vcPayload.end(), pairStr.begin(), pairStr.end());
			}

			otherBlocks.push_back(std::make_pair(static_cast<unsigned char>(4), vcPayload));
			otherBlocks.push_back(std::make_pair(static_cast<unsigned char>(1), std::vector<unsigned char>(512, 0)));

			std::ofstream outFile(flacPath.GetString(), std::ios::binary | std::ios::trunc);
			if (outFile.is_open()) {
				outFile.write("fLaC", 4);
				for (size_t i = 0; i < otherBlocks.size(); ++i) {
					unsigned char hdr[4];
					unsigned char lastFlag = (i == otherBlocks.size() - 1) ? 0x80 : 0x00;
					uint32_t sz = static_cast<uint32_t>(otherBlocks[i].second.size());
					hdr[0] = lastFlag | (otherBlocks[i].first & 0x7F);
					hdr[1] = static_cast<unsigned char>((sz >> 16) & 0xFF);
					hdr[2] = static_cast<unsigned char>((sz >> 8) & 0xFF);
					hdr[3] = static_cast<unsigned char>(sz & 0xFF);
					outFile.write(reinterpret_cast<char*>(hdr), 4);
					if (sz > 0) outFile.write(reinterpret_cast<char*>(otherBlocks[i].second.data()), sz);
				}
				if (audioOffset < fileData.size()) {
					outFile.write(reinterpret_cast<char*>(&fileData[audioOffset]), fileData.size() - audioOffset);
				}
				outFile.close();
				result = true;
			}
		}
	}

	if (wasPlayingCurrent) {
		PlayMp3(flacPath);
		if (m_pMediaSession && savedPosMs > 0) {
			PROPVARIANT varPos;
			PropVariantInit(&varPos);
			varPos.vt = VT_I8;
			varPos.hVal.QuadPart = static_cast<LONGLONG>(savedPosMs) * 10000;
			m_pMediaSession->Start(&GUID_NULL, &varPos);
			PropVariantClear(&varPos);
		}
		if (wasPaused) OnBnClickedBtnPause();
	}
	return result;
}






bool CLyricsPlayerDlg::WriteM4aTagsToFile(const CString& m4aPath, const Mp3TagInfo& tags, bool onlyNonEmpty) {
	if (!IsM4aFile(m4aPath)) return false;

	bool wasPlayingCurrent = (m_currentMp3Path.CompareNoCase(m4aPath) == 0);
	bool wasPaused = m_isPaused;
	long savedPosMs = 0;

	if (wasPlayingCurrent) {
		if (m_pMediaSession) {
			IMFClock* pClock = nullptr;
			if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
				IMFPresentationClock* pPresClock = nullptr;
				if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
					MFTIME time100ns = 0;
					if (SUCCEEDED(pPresClock->GetTime(&time100ns))) savedPosMs = static_cast<long>(time100ns / 10000);
					pPresClock->Release();
				}
				pClock->Release();
			}
		}
		CleanupMediaFoundation();
	}

	bool result = false;
	std::ifstream inFile(m4aPath.GetString(), std::ios::binary);
	if (inFile.is_open()) {
		std::vector<unsigned char> buf((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
		inFile.close();

		auto readU32 = [&](size_t off) -> uint32_t {
			return (static_cast<uint32_t>(buf[off]) << 24) | (static_cast<uint32_t>(buf[off + 1]) << 16) |
				(static_cast<uint32_t>(buf[off + 2]) << 8) | static_cast<uint32_t>(buf[off + 3]);
		};
		auto writeU32 = [&](std::vector<unsigned char>& target, size_t off, uint32_t val) {
			target[off] = static_cast<unsigned char>((val >> 24) & 0xFF);
			target[off + 1] = static_cast<unsigned char>((val >> 16) & 0xFF);
			target[off + 2] = static_cast<unsigned char>((val >> 8) & 0xFF);
			target[off + 3] = static_cast<unsigned char>(val & 0xFF);
		};
		auto findBox = [&](size_t start, size_t end, const char* id, size_t& boxPos, size_t& boxSize) -> bool {
			size_t p = start;
			while (p + 8 <= end) {
				uint32_t sz = readU32(p);
				if (sz < 8 || p + sz > end) break;
				if (memcmp(&buf[p + 4], id, 4) == 0) {
					boxPos = p;
					boxSize = sz;
					return true;
				}
				p += sz;
			}
			return false;
		};

		size_t moovPos, moovSz, udtaPos, udtaSz, metaPos, metaSz, ilstPos, ilstSz, mdatPos = 0, mdatSz = 0;
		findBox(0, buf.size(), "mdat", mdatPos, mdatSz);

		if (findBox(0, buf.size(), "moov", moovPos, moovSz) &&
			findBox(moovPos + 8, moovPos + moovSz, "udta", udtaPos, udtaSz) &&
			findBox(udtaPos + 8, udtaPos + udtaSz, "meta", metaPos, metaSz) &&
			metaSz >= 12 &&
			findBox(metaPos + 12, metaPos + metaSz, "ilst", ilstPos, ilstSz)) {

			// Bestehende Tag-Items in 'ilst' durchgehen
			std::vector<unsigned char> newIlstContent;
			size_t p = ilstPos + 8;
			size_t ilstEnd = ilstPos + ilstSz;
			while (p + 8 <= ilstEnd) {
				uint32_t itemSz = readU32(p);
				if (itemSz < 8 || p + itemSz > ilstEnd) break;
				std::string name(reinterpret_cast<char*>(&buf[p + 4]), 4);

				bool isEdited = (name == "\xA9" "nam" || name == "\xA9" "ART" || name == "\xA9" "alb" ||
					name == "\xA9" "day" || name == "\xA9" "gen" || name == "trkn" || name == "\xA9" "wrt");

				bool keep = !isEdited;
				if (isEdited && onlyNonEmpty) {
					if (name == "\xA9" "nam" && tags.title.IsEmpty()) keep = true;
					else if (name == "\xA9" "ART" && tags.artist.IsEmpty()) keep = true;
					else if (name == "\xA9" "alb" && tags.album.IsEmpty()) keep = true;
					else if (name == "\xA9" "day" && tags.year.IsEmpty()) keep = true;
					else if (name == "\xA9" "gen" && tags.genre.IsEmpty()) keep = true;
					else if (name == "trkn" && tags.track.IsEmpty()) keep = true;
					else if (name == "\xA9" "wrt" && tags.composer.IsEmpty()) keep = true;
				}

				if (keep) {
					newIlstContent.insert(newIlstContent.end(), buf.begin() + p, buf.begin() + p + itemSz);
				}
				p += itemSz;
			}

			// Neue UTF-8 Text-Atoms anhängen
			auto appendTextAtom = [&](const char* atomId, const CString& text) {
				if (text.IsEmpty()) return;
				std::string utf8 = ToUtf8(text);
				uint32_t dataAtomSz = static_cast<uint32_t>(16 + utf8.size());
				uint32_t outerAtomSz = 8 + dataAtomSz;

				std::vector<unsigned char> atom(outerAtomSz, 0);
				writeU32(atom, 0, outerAtomSz);
				memcpy(&atom[4], atomId, 4);
				writeU32(atom, 8, dataAtomSz);
				memcpy(&atom[12], "data", 4);
				writeU32(atom, 16, 1); // Type 1 = UTF-8
				writeU32(atom, 20, 0); // Locale
				if (!utf8.empty()) memcpy(&atom[24], utf8.data(), utf8.size());

				newIlstContent.insert(newIlstContent.end(), atom.begin(), atom.end());
			};

			appendTextAtom("\xA9" "nam", tags.title);
			appendTextAtom("\xA9" "ART", tags.artist);
			appendTextAtom("\xA9" "alb", tags.album);
			appendTextAtom("\xA9" "day", tags.year);
			appendTextAtom("\xA9" "gen", tags.genre);
			appendTextAtom("\xA9" "wrt", tags.composer);

			if (!tags.track.IsEmpty()) {
				int trk = _wtoi(tags.track);
				if (trk > 0) {
					std::vector<unsigned char> trkAtom(32, 0);
					writeU32(trkAtom, 0, 32);
					memcpy(&trkAtom[4], "trkn", 4);
					writeU32(trkAtom, 8, 24);
					memcpy(&trkAtom[12], "data", 4);
					writeU32(trkAtom, 16, 0); // Type 0 = Binary
					trkAtom[26] = static_cast<unsigned char>((trk >> 8) & 0xFF);
					trkAtom[27] = static_cast<unsigned char>(trk & 0xFF);
					newIlstContent.insert(newIlstContent.end(), trkAtom.begin(), trkAtom.end());
				}
			}

			int64_t newIlstSz = 8 + static_cast<int64_t>(newIlstContent.size());
			int64_t delta = newIlstSz - static_cast<int64_t>(ilstSz);

			// Neue Datei zusammensetzen
			std::vector<unsigned char> outBuf;
			outBuf.reserve(static_cast<size_t>(static_cast<int64_t>(buf.size()) + delta));
			outBuf.insert(outBuf.end(), buf.begin(), buf.begin() + ilstPos + 8);
			outBuf.insert(outBuf.end(), newIlstContent.begin(), newIlstContent.end());
			outBuf.insert(outBuf.end(), buf.begin() + ilstEnd, buf.end());

			// Container-Größen (moov, udta, meta, ilst) aktualisieren
			writeU32(outBuf, moovPos, static_cast<uint32_t>(static_cast<int64_t>(moovSz) + delta));
			writeU32(outBuf, udtaPos, static_cast<uint32_t>(static_cast<int64_t>(udtaSz) + delta));
			writeU32(outBuf, metaPos, static_cast<uint32_t>(static_cast<int64_t>(metaSz) + delta));
			writeU32(outBuf, ilstPos, static_cast<uint32_t>(newIlstSz));

			// Falls 'moov' VOR 'mdat' liegt -> alle 'stco' / 'co64' Offsets im neuen 'moov' um delta verschieben!
			if (delta != 0 && mdatPos > moovPos) {
				size_t newMoovEnd = moovPos + static_cast<size_t>(static_cast<int64_t>(moovSz) + delta);
				for (size_t k = moovPos + 8; k + 16 <= newMoovEnd; ++k) {
					if (memcmp(&outBuf[k + 4], "stco", 4) == 0) {
						uint32_t boxLen = (static_cast<uint32_t>(outBuf[k]) << 24) | (static_cast<uint32_t>(outBuf[k + 1]) << 16) |
							(static_cast<uint32_t>(outBuf[k + 2]) << 8) | static_cast<uint32_t>(outBuf[k + 3]);
						uint32_t entryCount = (static_cast<uint32_t>(outBuf[k + 12]) << 24) | (static_cast<uint32_t>(outBuf[k + 13]) << 16) |
							(static_cast<uint32_t>(outBuf[k + 14]) << 8) | static_cast<uint32_t>(outBuf[k + 15]);
						if (boxLen >= 16 + entryCount * 4 && k + boxLen <= newMoovEnd) {
							for (uint32_t e = 0; e < entryCount; ++e) {
								size_t offPos = k + 16 + e * 4;
								uint32_t oldOff = (static_cast<uint32_t>(outBuf[offPos]) << 24) | (static_cast<uint32_t>(outBuf[offPos + 1]) << 16) |
									(static_cast<uint32_t>(outBuf[offPos + 2]) << 8) | static_cast<uint32_t>(outBuf[offPos + 3]);
								writeU32(outBuf, offPos, static_cast<uint32_t>(static_cast<int64_t>(oldOff) + delta));
							}
						}
					}
				}
			}

			std::ofstream outFile(m4aPath.GetString(), std::ios::binary | std::ios::trunc);
			if (outFile.is_open()) {
				outFile.write(reinterpret_cast<char*>(outBuf.data()), outBuf.size());
				outFile.close();
				result = true;
			}
		}
	}

	if (wasPlayingCurrent) {
		PlayMp3(m4aPath);
		if (m_pMediaSession && savedPosMs > 0) {
			PROPVARIANT varPos;
			PropVariantInit(&varPos);
			varPos.vt = VT_I8;
			varPos.hVal.QuadPart = static_cast<LONGLONG>(savedPosMs) * 10000;
			m_pMediaSession->Start(&GUID_NULL, &varPos);
			PropVariantClear(&varPos);
		}
		if (wasPaused) OnBnClickedBtnPause();
	}
	return result;
}







void CLyricsPlayerDlg::RefreshArtistBranchInTree(const CString& artistName, const CString& selectAlbum, const CString& selectTrackPath) {
	CString cleanTargetArtist = artistName;
	cleanTargetArtist.Trim();
	if (cleanTargetArtist.IsEmpty()) return;

	m_treeMusic.SetRedraw(FALSE);

	// 1. Alten Interpreten-Zweig im TreeView suchen und inklusive CString*-Speicher entfernen
	HTREEITEM hArtist = m_treeMusic.GetRootItem();
	while (hArtist != NULL) {
		HTREEITEM hNextArtist = m_treeMusic.GetNextSiblingItem(hArtist);
		CString itemText = m_treeMusic.GetItemText(hArtist);
		itemText.Trim();

		if (itemText.CompareNoCase(cleanTargetArtist) == 0) {
			HTREEITEM hAlbum = m_treeMusic.GetChildItem(hArtist);
			while (hAlbum != NULL) {
				HTREEITEM hTrack = m_treeMusic.GetChildItem(hAlbum);
				while (hTrack != NULL) {
					CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
					if (pPath != nullptr) {
						delete pPath;
						m_treeMusic.SetItemData(hTrack, 0);
					}
					hTrack = m_treeMusic.GetNextSiblingItem(hTrack);
				}
				hAlbum = m_treeMusic.GetNextSiblingItem(hAlbum);
			}

			if (m_hPlayingItem != NULL) {
				HTREEITEM hCheck = m_treeMusic.GetParentItem(m_hPlayingItem);
				if (hCheck != NULL && m_treeMusic.GetParentItem(hCheck) == hArtist) {
					m_hPlayingItem = NULL;
				}
			}

			m_treeMusic.DeleteItem(hArtist);
		}
		hArtist = hNextArtist;
	}

	// 2. Alle Alben & Titel dieses Interpreten aus der SQLite-Datenbank laden
	struct TrackRow {
		CString artist;
		CString album;
		CString title;
		CString filePath;
	};
	std::vector<TrackRow> rows;

	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		const char* sql = "SELECT Artist, Album, Title, FilePath FROM Tracks "
			"WHERE TRIM(Artist) = ? COLLATE NOCASE "
			"ORDER BY Album COLLATE NOCASE ASC, FilePath COLLATE NOCASE ASC;";
		sqlite3_stmt* stmt = nullptr;
		if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
			std::string uArt = ToUtf8(cleanTargetArtist);
			sqlite3_bind_text(stmt, 1, uArt.c_str(), -1, SQLITE_TRANSIENT);

			while (sqlite3_step(stmt) == SQLITE_ROW) {
				TrackRow r;
				r.artist = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
				r.album = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
				r.title = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
				r.filePath = FromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
				r.artist.Trim();
				r.album.Trim();
				r.title.Trim();
				rows.push_back(r);
			}
			sqlite3_finalize(stmt);
		}
		sqlite3_close(db);
	}

	// 3. Zweig alphabetisch sortiert und duplikatfrei neu einfügen
	HTREEITEM hItemToSelect = NULL;
	HTREEITEM hAlbumToFocus = NULL;

	if (!rows.empty()) {
		HTREEITEM hInsertAfter = TVI_FIRST;
		HTREEITEM hCur = m_treeMusic.GetRootItem();
		while (hCur != NULL) {
			CString curName = m_treeMusic.GetItemText(hCur);
			if (curName.CompareNoCase(rows[0].artist) < 0) {
				hInsertAfter = hCur;
			}
			else {
				break;
			}
			hCur = m_treeMusic.GetNextSiblingItem(hCur);
		}

		HTREEITEM hNewArtist = m_treeMusic.InsertItem(rows[0].artist, 0, 0, TVI_ROOT, hInsertAfter);
		HTREEITEM hCurAlbum = NULL;
		CString lastAlbum;
		bool albumHasCover = false;
		std::set<std::wstring> seenPaths;
		std::set<std::wstring> seenTitlesInAlbum;

		auto toLowerW = [](const CString& s) {
			std::wstring w = s.GetString();
			std::transform(w.begin(), w.end(), w.begin(), ::towlower);
			return w;
		};

		for (size_t i = 0; i < rows.size(); ++i) {
			const TrackRow& r = rows[i];

			// Doppelte Dateipfade komplett überspringen
			if (!seenPaths.insert(toLowerW(r.filePath)).second) {
				continue;
			}

			if (r.album.CompareNoCase(lastAlbum) != 0) {
				lastAlbum = r.album;
				seenTitlesInAlbum.clear();
				albumHasCover = false;

				int coverIdx = 2;
				HBITMAP hBmp = CreateScaledCoverBitmap(r.filePath);
				if (hBmp != NULL) {
					int added = ImageList_Add(m_imageList.GetSafeHandle(), hBmp, NULL);
					DeleteObject(hBmp);
					if (added != -1) {
						coverIdx = added;
						albumHasCover = true;
					}
				}

				hCurAlbum = m_treeMusic.InsertItem(r.album, coverIdx, coverIdx, hNewArtist);
				if (!selectAlbum.IsEmpty() && r.album.CompareNoCase(selectAlbum) == 0) {
					hItemToSelect = hCurAlbum;
					hAlbumToFocus = hCurAlbum;
				}
			}
			else if (!albumHasCover && hCurAlbum != NULL) {
				HBITMAP hBmp = CreateScaledCoverBitmap(r.filePath);
				if (hBmp != NULL) {
					int added = ImageList_Add(m_imageList.GetSafeHandle(), hBmp, NULL);
					DeleteObject(hBmp);
					if (added != -1) {
						m_treeMusic.SetItemImage(hCurAlbum, added, added);
						albumHasCover = true;
					}
				}
			}

			// Doppelte Titel innerhalb desselben Albums verhindern
			if (!seenTitlesInAlbum.insert(toLowerW(r.title)).second) {
				continue;
			}

			HTREEITEM hTrack = m_treeMusic.InsertItem(r.title, 1, 1, hCurAlbum);
			CString* pPath = new CString(r.filePath);
			m_treeMusic.SetItemData(hTrack, reinterpret_cast<DWORD_PTR>(pPath));

			if (!selectTrackPath.IsEmpty() && r.filePath.CompareNoCase(selectTrackPath) == 0) {
				hItemToSelect = hTrack;
				hAlbumToFocus = hCurAlbum;
				m_hPlayingItem = hTrack;
			}
		}

		m_treeMusic.Expand(hNewArtist, TVE_EXPAND);
		if (hAlbumToFocus != NULL) {
			m_treeMusic.Expand(hAlbumToFocus, TVE_EXPAND);
		}
	}

	m_treeMusic.SetRedraw(TRUE);

	HTREEITEM hJumpTarget = (hAlbumToFocus != NULL) ? hAlbumToFocus : hItemToSelect;
	if (hJumpTarget != NULL) {
		m_treeMusic.EnsureVisible(hJumpTarget);
		m_treeMusic.SelectSetFirstVisible(hJumpTarget);
	}

	m_treeMusic.Invalidate(FALSE);
	UpdateLibraryStats();
}


void CLyricsPlayerDlg::OnBnClickedBtnClearDb() {
	if (m_isScanning || m_pWorkerThread != nullptr) {
		AfxMessageBox(L"Bitte warten, bis der aktuelle Vorgang abgeschlossen ist.", MB_ICONINFORMATION);
		return;
	}

	int answer = AfxMessageBox(L"Möchtest du wirklich die gesamte Musikdatenbank und die Liste löschen?",
		MB_YESNO | MB_ICONWARNING);
	if (answer != IDYES) {
		return;
	}

	// 1. Laufende Wiedergabe stoppen & Media Foundation freigeben
	OnBnClickedBtnStop();
	CleanupMediaFoundation();
	m_currentMp3Path.Empty();
	m_hPlayingItem = NULL;

	// 2. Alle gespeicherten Track-Pfade (CString*) im TreeView sauber freigeben & Baum leeren
	m_treeMusic.SetRedraw(FALSE);
	HTREEITEM hArtist = m_treeMusic.GetRootItem();
	while (hArtist != NULL) {
		HTREEITEM hAlbum = m_treeMusic.GetChildItem(hArtist);
		while (hAlbum != NULL) {
			HTREEITEM hTrack = m_treeMusic.GetChildItem(hAlbum);
			while (hTrack != NULL) {
				CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
				if (pPath != nullptr) {
					delete pPath;
				}
				hTrack = m_treeMusic.GetNextSiblingItem(hTrack);
			}
			hAlbum = m_treeMusic.GetNextSiblingItem(hAlbum);
		}
		hArtist = m_treeMusic.GetNextSiblingItem(hArtist);
	}
	m_treeMusic.DeleteAllItems();
	m_treeMusic.SetRedraw(TRUE);

	// 3. Tabelle "Tracks" in der SQLite-Datenbank leeren (Settings bleiben erhalten)
	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		sqlite3_exec(db, "DELETE FROM Tracks;", NULL, NULL, NULL);
		sqlite3_exec(db, "VACUUM;", NULL, NULL, NULL); // Datenbankdatei auf Festplatte verkleinern
		sqlite3_close(db);
	}

	// 4. UI-Anzeigen (Cover, Lyrics, ID3-Felder & Statistik) zurücksetzen
	if (m_pEmbeddedCover != nullptr) {
		delete m_pEmbeddedCover;
		m_pEmbeddedCover = nullptr;
	}
	m_currentCoverPath.Empty();
	m_lyrics.clear();
	m_listLyrics.ResetContent();
	ClearId3Edits();
	UpdateLibraryStats();
	Invalidate(FALSE);
}





bool CLyricsPlayerDlg::WriteLyricsToPdfFile(const CString& pdfPath, const CString& headerTitle, const std::vector<CString>& lines, int fontSizePt) {
	// Hilfs-Lambda: CString in PDF WinAnsiEncoding (CP1252) umwandeln & PDF-Sonderzeichen escapen
	auto toPdfWinAnsi = [](const CString& str) -> std::string {
		int len = WideCharToMultiByte(1252, 0, str.GetString(), -1, NULL, 0, NULL, NULL);
		if (len <= 1) return "";
		std::string cp1252(len - 1, '\0');
		WideCharToMultiByte(1252, 0, str.GetString(), -1, &cp1252[0], len, NULL, NULL);

		std::string escaped;
		escaped.reserve(cp1252.size() + 16);
		for (size_t i = 0; i < cp1252.size(); ++i) {
			unsigned char c = static_cast<unsigned char>(cp1252[i]);
			if (c == '(' || c == ')' || c == '\\') {
				escaped.push_back('\\');
				escaped.push_back(c);
			}
			else if (c >= 32) {
				escaped.push_back(c);
			}
		}
		return escaped;
	};

	// Seitenlayout A4 (595 x 842 pt) berechnen
	const int pageWidth = 595;
	const int pageHeight = 842;
	const int marginX = 50;
	const int marginTop = 55;
	const int marginBot = 50;
	const int lineHeight = static_cast<int>(fontSizePt * 1.45);
	if (lineHeight < 10) return false;

	// Alle Textzeilen auf A4-Seiten verteilen
	std::vector<std::string> pageStreams;
	std::string curStream;
	int curY = pageHeight - marginTop;

	// Überschrift (Interpret - Titel) fett auf Seite 1
	if (!headerTitle.IsEmpty()) {
		int titleSize = fontSizePt + 3;
		curStream += "BT /F2 " + std::to_string(titleSize) + " Tf " +
			std::to_string(marginX) + " " + std::to_string(curY) + " Td (" +
			toPdfWinAnsi(headerTitle) + ") Tj ET\n";
		curY -= static_cast<int>(titleSize * 2.0);
	}

	for (size_t i = 0; i < lines.size(); ++i) {
		if (curY < marginBot) {
			pageStreams.push_back(curStream);
			curStream.clear();
			curY = pageHeight - marginTop;
		}

		std::string pdfText = toPdfWinAnsi(lines[i]);
		if (!pdfText.empty()) {
			curStream += "BT /F1 " + std::to_string(fontSizePt) + " Tf " +
				std::to_string(marginX) + " " + std::to_string(curY) + " Td (" +
				pdfText + ") Tj ET\n";
		}
		curY -= lineHeight;
	}
	if (!curStream.empty() || pageStreams.empty()) {
		pageStreams.push_back(curStream);
	}

	// PDF 1.4 Struktur aufbauen
	// Objekt 1: Catalog, Objekt 2: Pages, Objekt 3: Font Helvetica, Objekt 4: Font Helvetica-Bold
	// Ab Objekt 5: je Seite ein Page-Objekt + ein Content-Stream-Objekt
	std::vector<std::string> objects;
	objects.push_back(""); // Index 0 unbenutzt

	int pageCount = static_cast<int>(pageStreams.size());
	std::string kidsList;
	for (int p = 0; p < pageCount; ++p) {
		int pageObjNum = 5 + p * 2;
		kidsList += std::to_string(pageObjNum) + " 0 R ";
	}

	objects.push_back("<< /Type /Catalog /Pages 2 0 R >>");
	objects.push_back("<< /Type /Pages /Kids [ " + kidsList + "] /Count " + std::to_string(pageCount) + " >>");
	objects.push_back("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>");
	objects.push_back("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>");

	for (int p = 0; p < pageCount; ++p) {
		int contentObjNum = 6 + p * 2;
		std::string pageDict = "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " +
			std::to_string(pageWidth) + " " + std::to_string(pageHeight) +
			"] /Resources << /Font << /F1 3 0 R /F2 4 0 R >> >> /Contents " +
			std::to_string(contentObjNum) + " 0 R >>";
		objects.push_back(pageDict);

		const std::string& st = pageStreams[p];
		std::string streamObj = "<< /Length " + std::to_string(st.size()) + " >>\nstream\n" + st + "endstream";
		objects.push_back(streamObj);
	}

	// Datei binär mit gültiger Cross-Reference-Table (xref) schreiben
	std::ofstream out(pdfPath.GetString(), std::ios::binary | std::ios::trunc);
	if (!out.is_open()) return false;

	out << "%PDF-1.4\n";
	std::vector<size_t> offsets(objects.size(), 0);

	for (size_t i = 1; i < objects.size(); ++i) {
		offsets[i] = static_cast<size_t>(out.tellp());
		out << i << " 0 obj\n" << objects[i] << "\nendobj\n";
	}

	size_t xrefPos = static_cast<size_t>(out.tellp());
	out << "xref\n0 " << objects.size() << "\n";
	out << "0000000000 65535 f \n";
	char buf[32];
	for (size_t i = 1; i < objects.size(); ++i) {
		sprintf_s(buf, "%010zu 00000 n \n", offsets[i]);
		out << buf;
	}

	out << "trailer\n<< /Size " << objects.size() << " /Root 1 0 R >>\n";
	out << "startxref\n" << xrefPos << "\n%%EOF";
	out.close();

	return true;
}

void CLyricsPlayerDlg::OnCreatePdf() {
	HTREEITEM hTrack = m_hContextTreeItem;
	m_hContextTreeItem = NULL;

	if (hTrack == NULL) return;
	CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
	if (pTrackPath == nullptr || pTrackPath->IsEmpty()) return;

	// Sicherstellen, dass m_listLyrics exakt den Text dieses Liedes anzeigt
	if (m_currentMp3Path.CompareNoCase(*pTrackPath) != 0) {
		m_treeMusic.SelectItem(hTrack);
	}

	int lineCount = m_listLyrics.GetCount();
	if (lineCount <= 0) {
		AfxMessageBox(L"Für dieses Lied sind aktuell keine Lyrics in der Liste vorhanden.", MB_ICONINFORMATION);
		return;
	}

	// 1. Dialog zur Auswahl der Schriftgröße öffnen
	CPdfFontDlg fontDlg(this);
	if (fontDlg.DoModal() != IDOK) {
		return;
	}
	int chosenFontSize = fontDlg.m_selectedFontSize;

	// 2. Standard-Dateiname ("Interpret - Titel.pdf") & SaveAs-Dialog öffnen
	HTREEITEM hAlbum = m_treeMusic.GetParentItem(hTrack);
	HTREEITEM hArtist = (hAlbum != NULL) ? m_treeMusic.GetParentItem(hAlbum) : NULL;
	CString artistName = (hArtist != NULL) ? m_treeMusic.GetItemText(hArtist) : L"";
	CString songTitle = m_treeMusic.GetItemText(hTrack);

	CString defaultFileName = artistName.IsEmpty() ? songTitle : (artistName + L" - " + songTitle);
	const wchar_t* invalidChars = L"\\/:*?\"<>|";
	for (int i = 0; invalidChars[i] != 0; ++i) {
		defaultFileName.Replace(invalidChars[i], L'_');
	}

	CFileDialog saveDlg(FALSE, L"pdf", defaultFileName,
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
		L"PDF-Dateien (*.pdf)|*.pdf||", this);
	if (saveDlg.DoModal() != IDOK) {
		return;
	}
	CString targetPdfPath = saveDlg.GetPathName();

	// 3. Alle Zeilen exakt so aus dem ListView (m_listLyrics) auslesen, wie sie dargestellt sind
	std::vector<CString> displayLines;
	displayLines.reserve(lineCount);
	for (int i = 0; i < lineCount; ++i) {
		CString lineText;
		m_listLyrics.GetText(i, lineText);
		displayLines.push_back(lineText);
	}

	// 4. PDF-Datei erstellen
	BeginWaitCursor();
	CString pdfHeader = artistName.IsEmpty() ? songTitle : (artistName + L" - " + songTitle);
	bool ok = WriteLyricsToPdfFile(targetPdfPath, pdfHeader, displayLines, chosenFontSize);
	EndWaitCursor();

	if (ok) {
		AfxMessageBox(L"PDF wurde erfolgreich erstellt:\n" + targetPdfPath, MB_ICONINFORMATION);
	}
	else {
		AfxMessageBox(L"Fehler beim Erstellen der PDF-Datei.", MB_ICONERROR);
	}
}



struct WaveExtractParams {
	CLyricsPlayerDlg* pDlg;
	CString filePath;
	long genId;
};

void CLyricsPlayerDlg::StartWaveformExtraction(const CString& audioPath) {
	long newGenId = InterlockedIncrement(&m_waveGenerationId);
	{
		CSingleLock lock(&m_csWaveform, TRUE);
		m_waveformPeaks.clear();
		m_waveCurrentPosMs = 0;
	}

	if (m_picWaveform.GetSafeHwnd()) {
		CRect rc;
		m_picWaveform.GetWindowRect(&rc);
		ScreenToClient(&rc);
		InvalidateRect(&rc, FALSE);
	}

	WaveExtractParams* pParams = new WaveExtractParams();
	pParams->pDlg = this;
	pParams->filePath = audioPath;
	pParams->genId = newGenId;

	AfxBeginThread(ExtractWaveformThreadProc, pParams);
}

UINT AFX_CDECL CLyricsPlayerDlg::ExtractWaveformThreadProc(LPVOID pParam) {
	WaveExtractParams* pParams = reinterpret_cast<WaveExtractParams*>(pParam);
	CLyricsPlayerDlg* pDlg = pParams->pDlg;
	CString path = pParams->filePath;
	long genId = pParams->genId;
	delete pParams;

	CoInitializeEx(NULL, COINIT_MULTITHREADED);
	MFStartup(MF_VERSION);

	IMFSourceReader* pReader = nullptr;
	HRESULT hr = MFCreateSourceReaderFromURL(path, NULL, &pReader);
	if (SUCCEEDED(hr) && pReader) {
		// PCM 16-Bit als Ausgabeformat anfordern (funktioniert für MP3, FLAC, OGG & M4A)
		IMFMediaType* pAudioType = nullptr;
		MFCreateMediaType(&pAudioType);
		pAudioType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
		pAudioType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
		pAudioType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);

		hr = pReader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), NULL, pAudioType);
		pAudioType->Release();

		if (SUCCEEDED(hr)) {
			IMFMediaType* pActualType = nullptr;
			UINT32 sampleRate = 44100;
			UINT32 channels = 2;
			if (SUCCEEDED(pReader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &pActualType))) {
				pActualType->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &sampleRate);
				pActualType->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels);
				pActualType->Release();
			}

			// 20 Peaks pro Sekunde (1 Peak = 50 ms)
			const size_t samplesPerBucket = (sampleRate * channels) / 20;
			size_t currentSampleCount = 0;
			int maxAbsInBucket = 0;

			std::vector<float> localPeaks;
			localPeaks.reserve(6000);

			while (pDlg->m_waveGenerationId == genId) {
				DWORD streamIndex = 0, flags = 0;
				LONGLONG timestamp = 0;
				IMFSample* pSample = nullptr;

				hr = pReader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
					0, &streamIndex, &flags, &timestamp, &pSample);
				if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
					if (pSample) pSample->Release();
					break;
				}

				if (pSample) {
					IMFMediaBuffer* pBuffer = nullptr;
					if (SUCCEEDED(pSample->ConvertToContiguousBuffer(&pBuffer))) {
						BYTE* pData = nullptr;
						DWORD dataLen = 0;
						if (SUCCEEDED(pBuffer->Lock(&pData, NULL, &dataLen))) {
							const int16_t* pcm = reinterpret_cast<const int16_t*>(pData);
							size_t numSamples = dataLen / sizeof(int16_t);

							for (size_t i = 0; i < numSamples; ++i) {
								int absVal = std::abs(static_cast<int>(pcm[i]));
								if (absVal > maxAbsInBucket) maxAbsInBucket = absVal;

								currentSampleCount++;
								if (currentSampleCount >= samplesPerBucket) {
									float norm = static_cast<float>(maxAbsInBucket) / 32768.0f;
									// Leichte Dynamik-Anhebung, damit auch ruhigere Passagen gut sichtbar sind
									norm = std::pow(norm, 0.75f);
									if (norm > 1.0f) norm = 1.0f;
									localPeaks.push_back(norm);

									currentSampleCount = 0;
									maxAbsInBucket = 0;
								}
							}
							pBuffer->Unlock();
						}
						pBuffer->Release();
					}
					pSample->Release();
				}

				// Alle ~1,5 Sekunden (30 neue Peaks) Zwischenstand an die Anzeige übergeben -> Live-Band startet sofort!
				if (localPeaks.size() % 30 == 0 && !localPeaks.empty() && pDlg->m_waveGenerationId == genId) {
					CSingleLock lock(&pDlg->m_csWaveform, TRUE);
					pDlg->m_waveformPeaks = localPeaks;
				}
			}

			if (pDlg->m_waveGenerationId == genId) {
				CSingleLock lock(&pDlg->m_csWaveform, TRUE);
				pDlg->m_waveformPeaks = std::move(localPeaks);
			}
		}
		pReader->Release();
	}

	MFShutdown();
	CoUninitialize();
	return 0;
}





void CLyricsPlayerDlg::DrawScrollingWaveform(CDC& dc, const CRect& rect) {
	int w = rect.Width();
	int h = rect.Height();
	if (w <= 4 || h <= 4) return;

	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap memBmp;
	memBmp.CreateCompatibleBitmap(&dc, w, h);
	CBitmap* pOldBmp = memDC.SelectObject(&memBmp);

	// 1. Hintergrund & horizontale Nulllinie
	memDC.FillSolidRect(0, 0, w, h, COLOR_WAVE_BG);
	int midY = h / 2;
	memDC.FillSolidRect(0, midY, w, 1, RGB(60, 48, 38));

	const int barWidth = 3;
	const int barGap = 2;
	const int stepPx = barWidth + barGap;
	int centerX = w / 2;

	// 2. Nur den aktuell sichtbaren Ausschnitt unter kurzem Lock zeichnen
	{
		CSingleLock lock(&m_csWaveform, TRUE);
		if (!m_waveformPeaks.empty()) {
			double exactIndex = static_cast<double>(m_waveCurrentPosMs) / 50.0;
			int halfBars = (w / 2) / stepPx + 2;
			int minIdx = static_cast<int>(exactIndex) - halfBars;
			int maxIdx = static_cast<int>(exactIndex) + halfBars;
			int totalPeaks = static_cast<int>(m_waveformPeaks.size());

			for (int idx = minIdx; idx <= maxIdx; ++idx) {
				if (idx < 0 || idx >= totalPeaks) continue;

				double offsetFromCenter = (static_cast<double>(idx) - exactIndex) * stepPx;
				int drawX = centerX + static_cast<int>(offsetFromCenter) - (barWidth / 2);

				if (drawX + barWidth < 0 || drawX > w) continue;

				float amp = m_waveformPeaks[idx];
				int barHalfH = static_cast<int>(amp * (midY - 3));
				if (barHalfH < 1) barHalfH = 1;

				COLORREF barColor = (idx <= static_cast<int>(exactIndex)) ? COLOR_WAVE_PLAYED : COLOR_WAVE_UPCOMING;
				memDC.FillSolidRect(drawX, midY - barHalfH, barWidth, barHalfH * 2, barColor);
			}
		}
	}

	// 3. Zentrale rote Playhead-Linie
	memDC.FillSolidRect(centerX - 1, 2, 2, h - 4, COLOR_WAVE_CURSOR);

	// 4. In einem Rutsch auf den Dialog kopieren
	dc.BitBlt(rect.left, rect.top, w, h, &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
}



void CLyricsPlayerDlg::DrawRotatingDodecahedron(CDC& dc, const CRect& rect) {
	int w = rect.Width();
	int h = rect.Height();
	if (w <= 4 || h <= 4) return;

	// Double-Buffering gegen Flackern
	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap memBmp;
	memBmp.CreateCompatibleBitmap(&dc, w, h);
	CBitmap* pOldBmp = memDC.SelectObject(&memBmp);

	// 1. Hintergrund füllen
	memDC.FillSolidRect(0, 0, w, h, COLOR_DODECA_BG);

	// 2. Die 20 Eckpunkte eines regulären Dodekaeders (mit Goldenem Schnitt phi)
	const double phi = 1.618033988749895;
	const double invPhi = 1.0 / phi;

	struct Vec3 { double x, y, z; };
	static const Vec3 vertices[20] = {
		// 8 Würfel-Ecken (±1, ±1, ±1)
		{ -1, -1, -1 },{ -1, -1,  1 },{ -1,  1, -1 },{ -1,  1,  1 },
		{ 1, -1, -1 },{ 1, -1,  1 },{ 1,  1, -1 },{ 1,  1,  1 },
		// 4 Punkte (0, ±1/phi, ±phi)
		{ 0, -invPhi, -phi },{ 0, -invPhi,  phi },{ 0,  invPhi, -phi },{ 0,  invPhi,  phi },
		// 4 Punkte (±1/phi, ±phi, 0)
		{ -invPhi, -phi, 0 },{ -invPhi,  phi, 0 },{ invPhi, -phi, 0 },{ invPhi,  phi, 0 },
		// 4 Punkte (±phi, 0, ±1/phi)
		{ -phi, 0, -invPhi },{ -phi, 0,  invPhi },{ phi, 0, -invPhi },{ phi, 0,  invPhi }
	};

	// Die 30 Kanten (Indizes in vertices[20])
	static const int edges[30][2] = {
		{ 0,  8 },{ 0, 12 },{ 0, 16 },
		{ 1,  9 },{ 1, 12 },{ 1, 17 },
		{ 2, 10 },{ 2, 13 },{ 2, 16 },
		{ 3, 11 },{ 3, 13 },{ 3, 17 },
		{ 4,  8 },{ 4, 14 },{ 4, 18 },
		{ 5,  9 },{ 5, 14 },{ 5, 19 },
		{ 6, 10 },{ 6, 15 },{ 6, 18 },
		{ 7, 11 },{ 7, 15 },{ 7, 19 },
		{ 8, 10 },{ 9, 11 },
		{ 12, 14 },{ 13, 15 },
		{ 16, 17 },{ 18, 19 }
	};

	// 3. 3D-Rotation & perspektivische 2D-Projektion berechnen
	double sinX = std::sin(m_dodecaAngleX), cosX = std::cos(m_dodecaAngleX);
	double sinY = std::sin(m_dodecaAngleY), cosY = std::cos(m_dodecaAngleY);
	double sinZ = std::sin(m_dodecaAngleZ), cosZ = std::cos(m_dodecaAngleZ);

	double scale = (std::min)(w, h) * 0.42;
	double cx = w * 0.5;
	double cy = h * 0.5;
	const double cameraDist = 4.2;

	Gdiplus::PointF proj[20];
	for (int i = 0; i < 20; ++i) {
		double x = vertices[i].x;
		double y = vertices[i].y;
		double z = vertices[i].z;

		// Rotation um X-Achse
		double y1 = y * cosX - z * sinX;
		double z1 = y * sinX + z * cosX;

		// Rotation um Y-Achse
		double x2 = x * cosY + z1 * sinY;
		double z2 = -x * sinY + z1 * cosY;

		// Rotation um Z-Achse
		double x3 = x2 * cosZ - y1 * sinZ;
		double y3 = x2 * sinZ + y1 * cosZ;

		// Perspektivische Projektion
		double factor = cameraDist / (cameraDist - z2);
		proj[i].X = static_cast<Gdiplus::REAL>(cx + x3 * scale * factor);
		proj[i].Y = static_cast<Gdiplus::REAL>(cy + y3 * scale * factor);
	}

	// 4. Alle 30 Drahtgitter-Kanten mit Antialiasing zeichnen
	Gdiplus::Graphics graphics(memDC.GetSafeHdc());
	graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

	Gdiplus::Pen wirePen(Gdiplus::Color(255, GetRValue(COLOR_DODECA_WIRE),
		GetGValue(COLOR_DODECA_WIRE),
		GetBValue(COLOR_DODECA_WIRE)), 1.6f);

	for (int e = 0; e < 30; ++e) {
		int a = edges[e][0];
		int b = edges[e][1];
		graphics.DrawLine(&wirePen, proj[a], proj[b]);
	}

	// 5. Auf den Dialog übertragen
	dc.BitBlt(rect.left, rect.top, w, h, &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
}





void CLyricsPlayerDlg::OnDeleteSong() {
	HTREEITEM hTrack = m_hContextTreeItem;
	m_hContextTreeItem = NULL;

	if (hTrack == NULL) return;
	CString* pTrackPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
	if (pTrackPath == nullptr || pTrackPath->IsEmpty()) return;

	// 1. Sicherheitsabfrage (Ja / Nein)
	int answer = AfxMessageBox(
		L"Soll die Audiodatei wirklich gelöscht werden? Sie wird auf der Festplatte und aus der Datenbank gelöscht!",
		MB_YESNO | MB_ICONWARNING
		);
	if (answer != IDYES) {
		return; // Abbruch bei Nein
	}

	CString targetFile = *pTrackPath;

	// 2. Falls dieser Song gerade abgespielt wird -> Wiedergabe stoppen & Datei-Handle freigeben
	if (m_currentMp3Path.CompareNoCase(targetFile) == 0 || m_hPlayingItem == hTrack) {
		OnBnClickedBtnStop();
		CleanupMediaFoundation();
		m_currentMp3Path.Empty();
		m_hPlayingItem = NULL;
		m_lyrics.clear();
		m_listLyrics.ResetContent();
		ClearId3Edits();
	}

	// 3. Audiodatei und zugehörige .lrc-Datei von der Festplatte löschen
	fs::path audioPath(targetFile.GetString());
	fs::path lrcPath = audioPath;
	lrcPath.replace_extension(L".lrc");

	std::error_code ec;
	if (fs::exists(audioPath, ec)) {
		// Falls Datei schreibgeschützt ist, Schreibschutz vor dem Löschen entfernen
		fs::permissions(audioPath, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, ec);
		if (!fs::remove(audioPath, ec)) {
			AfxMessageBox(L"Die Audiodatei konnte nicht von der Festplatte gelöscht werden (Zugriff verweigert).", MB_ICONERROR);
			return;
		}
	}

	if (fs::exists(lrcPath, ec)) {
		fs::permissions(lrcPath, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, ec);
		fs::remove(lrcPath, ec);
	}

	// 4. Eintrag aus der SQLite-Datenbank löschen
	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		const char* sql = "DELETE FROM Tracks WHERE FilePath = ? COLLATE NOCASE;";
		sqlite3_stmt* stmt = nullptr;
		if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
			std::string uPath = ToUtf8(targetFile);
			sqlite3_bind_text(stmt, 1, uPath.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_step(stmt);
			sqlite3_finalize(stmt);
		}
		sqlite3_close(db);
	}

	// 5. Knoten aus dem TreeView löschen (und leere Elternknoten gleich mit aufräumen)
	HTREEITEM hAlbum = m_treeMusic.GetParentItem(hTrack);
	HTREEITEM hArtist = (hAlbum != NULL) ? m_treeMusic.GetParentItem(hAlbum) : NULL;

	delete pTrackPath;
	m_treeMusic.SetItemData(hTrack, 0);
	m_treeMusic.DeleteItem(hTrack);

	// Wenn das Album jetzt keine Songs mehr hat -> Album-Knoten entfernen
	if (hAlbum != NULL && !m_treeMusic.ItemHasChildren(hAlbum)) {
		m_treeMusic.DeleteItem(hAlbum);

		// Wenn der Interpret jetzt keine Alben mehr hat -> Interpreten-Knoten entfernen
		if (hArtist != NULL && !m_treeMusic.ItemHasChildren(hArtist)) {
			m_treeMusic.DeleteItem(hArtist);
		}
	}

	// 6. Statistik unter dem TreeView aktualisieren
	UpdateLibraryStats();
}





void CLyricsPlayerDlg::DrawScrollingMarquee(CDC& dc, const CRect& rect) {
	int w = rect.Width();
	int h = rect.Height();
	if (w <= 4 || h <= 4) return;

	CString activeText = m_marqueeText.IsEmpty()
		? L"LyricsPlayer --- by Grounddog 12/2026 --- Violent Squirrel Production"
		: m_marqueeText;

	// Double-Buffering gegen Flackern
	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap memBmp;
	memBmp.CreateCompatibleBitmap(&dc, w, h);
	CBitmap* pOldBmp = memDC.SelectObject(&memBmp);

	// 1. Hintergrund füllen
	memDC.FillSolidRect(0, 0, w, h, COLOR_MARQUEE_BG);

	// 2. Fette rote Schrift aktivieren
	CFont* pOldFont = memDC.SelectObject(&m_fontMarquee);
	memDC.SetTextColor(COLOR_MARQUEE_TEXT);
	memDC.SetBkMode(TRANSPARENT);

	CSize textSize = memDC.GetTextExtent(activeText);

	// Wenn der Text komplett links aus dem Bild gelaufen ist -> rechts wieder starten
	if (m_marqueeOffsetX < -textSize.cx) {
		m_marqueeOffsetX = w;
	}

	int drawY = (h - textSize.cy) / 2;
	memDC.TextOut(m_marqueeOffsetX, drawY, activeText);

	memDC.SelectObject(pOldFont);

	// 3. Fertiges Bild flackerfrei auf den Dialog übertragen
	dc.BitBlt(rect.left, rect.top, w, h, &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
}



// Hilfsfunktion zur Formatierung in [mm:ss.xx]
CString CLyricsPlayerDlg::FormatLrcTimestamp(long ms) {
	if (ms < 0) ms = 0;
	long totalSeconds = ms / 1000;
	long minutes = totalSeconds / 60;
	long seconds = totalSeconds % 60;
	long hundredths = (ms % 1000) / 10;

	CString tag;
	tag.Format(L"[%02ld:%02ld.%02ld]", minutes, seconds, hundredths);
	return tag;
}




void CLyricsPlayerDlg::RebuildLyricsVectorFromList() {
	m_lyrics.clear();
	int count = m_listLyrics.GetCount();
	for (int i = 0; i < count; ++i) {
		CString itemStr;
		m_listLyrics.GetText(i, itemStr);

		if (itemStr.GetLength() >= 8 && itemStr[0] == L'[') {
			int closePos = itemStr.Find(L']');
			if (closePos > 3) {
				CString timePart = itemStr.Mid(1, closePos - 1);
				CString textPart = itemStr.Mid(closePos + 1);
				textPart.TrimLeft();

				int colonPos = timePart.Find(L':');
				if (colonPos > 0) {
					int mins = _wtoi(timePart.Left(colonPos));
					double secs = _wtof(timePart.Mid(colonPos + 1));
					long ms = static_cast<long>(mins * 60000.0 + secs * 1000.0 + 0.5);

					decltype(m_lyrics)::value_type ll;
					ll.timeMs = ms;
					ll.text = textPart;
					m_lyrics.push_back(ll);

				}
			}
		}
	}
}

void CLyricsPlayerDlg::OnBnClickedBtnSetTimestamp() {
	if (!m_pMediaSession || m_isPaused) return;

	int count = m_listLyrics.GetCount();
	if (count <= 0) return;

	if (count == 1) {
		CString firstLine;
		m_listLyrics.GetText(0, firstLine);
		if (firstLine == L"Keine Lyrics gefunden") return;
	}

	int sel = m_listLyrics.GetCurSel();
	if (sel == LB_ERR || sel < 0) sel = 0;

	// 1. Aktuelle Wiedergabeposition aus Media Foundation holen
	long currentPosMs = 0;
	IMFClock* pClock = nullptr;
	if (SUCCEEDED(m_pMediaSession->GetClock(&pClock))) {
		IMFPresentationClock* pPresClock = nullptr;
		if (SUCCEEDED(pClock->QueryInterface(IID_PPV_ARGS(&pPresClock)))) {
			MFTIME time100ns = 0;
			if (SUCCEEDED(pPresClock->GetTime(&time100ns))) {
				currentPosMs = static_cast<long>(time100ns / 10000);
			}
			pPresClock->Release();
		}
		pClock->Release();
	}

	// 2. Bisherigen Text der Zeile holen & alten Zeitstempel (falls vorhanden) entfernen
	CString lineText;
	m_listLyrics.GetText(sel, lineText);
	if (lineText.GetLength() >= 7 && lineText[0] == L'[') {
		int closePos = lineText.Find(L']');
		if (closePos > 2 && closePos <= 12) {
			lineText = lineText.Mid(closePos + 1);
			lineText.TrimLeft();
		}
	}

	// 3. Neuen Zeitstempel voranstellen und Zeile ersetzen
	CString newLine = FormatLrcTimestamp(currentPosMs) + L" " + lineText;
	m_listLyrics.SetRedraw(FALSE);
	m_listLyrics.DeleteString(sel);
	m_listLyrics.InsertString(sel, newLine);

	// 4. Direkt auf die nächste Zeile springen, damit man flüssig weiterklicken kann
	int nextSel = (sel + 1 < count) ? (sel + 1) : sel;
	m_listLyrics.SetCurSel(nextSel);
	m_listLyrics.SetRedraw(TRUE);
	m_listLyrics.Invalidate(TRUE);

	// Während des manuellen Tappens verhindert m_bManualLrcEdit, dass OnTimer die Auswahl zurückspringen lässt
	m_bManualLrcEdit = true;
	RebuildLyricsVectorFromList();
}





void CLyricsPlayerDlg::OnBnClickedBtnClearTimestamps() {
	int count = m_listLyrics.GetCount();
	if (count <= 0) return;

	if (count == 1) {
		CString firstLine;
		m_listLyrics.GetText(0, firstLine);
		if (firstLine == L"Keine Lyrics gefunden") return;
	}

	int curSel = m_listLyrics.GetCurSel();
	m_listLyrics.SetRedraw(FALSE);

	for (int i = 0; i < count; ++i) {
		CString lineText;
		m_listLyrics.GetText(i, lineText);

		if (lineText.GetLength() >= 7 && lineText[0] == L'[') {
			int closePos = lineText.Find(L']');
			if (closePos > 2 && closePos <= 12) {
				lineText = lineText.Mid(closePos + 1);
				lineText.TrimLeft();

				m_listLyrics.DeleteString(i);
				m_listLyrics.InsertString(i, lineText);
			}
		}
	}

	if (curSel != LB_ERR && curSel < count) {
		m_listLyrics.SetCurSel(curSel);
	}

	m_listLyrics.SetRedraw(TRUE);
	m_listLyrics.Invalidate(TRUE);

	m_lyrics.clear();
	m_bManualLrcEdit = false;
}

void CLyricsPlayerDlg::OnBnClickedBtnSaveLrc() {
	if (m_currentMp3Path.IsEmpty()) {
		AfxMessageBox(L"Bitte zuerst einen Song auswählen.", MB_ICONINFORMATION);
		return;
	}

	int count = m_listLyrics.GetCount();
	if (count <= 0) {
		AfxMessageBox(L"Es sind keine Lyrics zum Speichern vorhanden.", MB_ICONINFORMATION);
		return;
	}

	if (count == 1) {
		CString firstLine;
		m_listLyrics.GetText(0, firstLine);
		if (firstLine == L"Keine Lyrics gefunden") {
			AfxMessageBox(L"Es sind keine Lyrics zum Speichern vorhanden.", MB_ICONINFORMATION);
			return;
		}
	}

	fs::path lrcPath(m_currentMp3Path.GetString());
	lrcPath.replace_extension(L".lrc");

	std::ofstream outFile(lrcPath.c_str(), std::ios::binary | std::ios::trunc);
	if (!outFile.is_open()) {
		AfxMessageBox(L"Die LRC-Datei konnte nicht gespeichert werden.", MB_ICONERROR);
		return;
	}

	// UTF-8 BOM schreiben, damit Umlaute in jedem Player sauber erkannt werden
	const unsigned char utf8Bom[3] = { 0xEF, 0xBB, 0xBF };
	outFile.write(reinterpret_cast<const char*>(utf8Bom), 3);

	for (int i = 0; i < count; ++i) {
		CString lineText;
		m_listLyrics.GetText(i, lineText);

		std::string utf8Line = ToUtf8(lineText);
		outFile.write(utf8Line.data(), utf8Line.size());
		outFile << "\r\n";
	}
	outFile.close();

	m_bManualLrcEdit = false;
	RebuildLyricsVectorFromList();

	CString msg;
	msg.Format(L"Lyrics wurden erfolgreich gespeichert:\n%s", lrcPath.c_str());
	AfxMessageBox(msg, MB_ICONINFORMATION);
}






void CLyricsPlayerDlg::UpdateLrcEditorButtonStates() {
	bool isActivelyPlaying = (m_pMediaSession != nullptr && !m_isPaused && !m_currentMp3Path.IsEmpty());
	if (m_btnSetTimestamp.GetSafeHwnd()) {
		m_btnSetTimestamp.EnableWindow(isActivelyPlaying ? TRUE : FALSE);
	}
}



void CLyricsPlayerDlg::LoadEmbeddedLyricsFromAudio(const CString& audioPath) {
	m_lyrics.clear();
	m_bManualLrcEdit = false;

	std::ifstream inFile(audioPath.GetString(), std::ios::binary);
	if (!inFile.is_open()) {
		m_listLyrics.ResetContent();
		m_listLyrics.Invalidate(TRUE);
		return;
	}

	// Maximal die ersten 2 MB einlesen (Metadaten/Tags liegen immer im Datei-Header, spart Zeit bei großen FLACs)
	inFile.seekg(0, std::ios::end);
	size_t fileSize = static_cast<size_t>(inFile.tellg());
	inFile.seekg(0, std::ios::beg);

	size_t readSize = (std::min)(fileSize, static_cast<size_t>(2 * 1024 * 1024));
	if (readSize < 12) {
		inFile.close();
		m_listLyrics.ResetContent();
		m_listLyrics.Invalidate(TRUE);
		return;
	}

	std::vector<unsigned char> data(readSize);
	inFile.read(reinterpret_cast<char*>(data.data()), readSize);
	inFile.close();

	CString extractedLyrics;

	// 1. MP3: ID3v2 USLT-Frame auslesen
	if (IsMp3File(audioPath) && data[0] == 'I' && data[1] == 'D' && data[2] == '3') {
		unsigned char verMajor = data[3];
		size_t tagSize = ((data[6] & 0x7F) << 21) | ((data[7] & 0x7F) << 14) |
			((data[8] & 0x7F) << 7) | (data[9] & 0x7F);
		size_t endPos = (std::min)(data.size(), 10 + tagSize);

		size_t pos = 10;
		while (pos + 10 <= endPos && data[pos] != 0) {
			std::string fid(reinterpret_cast<char*>(&data[pos]), 4);
			size_t fsize = (verMajor == 4)
				? (((data[pos + 4] & 0x7F) << 21) | ((data[pos + 5] & 0x7F) << 14) | ((data[pos + 6] & 0x7F) << 7) | (data[pos + 7] & 0x7F))
				: ((static_cast<size_t>(data[pos + 4]) << 24) | (static_cast<size_t>(data[pos + 5]) << 16) | (static_cast<size_t>(data[pos + 6]) << 8) | static_cast<size_t>(data[pos + 7]));

			if (fsize == 0 || pos + 10 + fsize > endPos) break;

			if (fid == "USLT" && fsize > 4) {
				const unsigned char* p = &data[pos + 10];
				unsigned char enc = p[0];
				size_t textStart = 4;

				if (enc == 1 || enc == 2) {
					while (textStart + 1 < fsize) {
						if (p[textStart] == 0 && p[textStart + 1] == 0) {
							textStart += 2;
							break;
						}
						textStart += 2;
					}
					if (textStart + 1 < fsize) {
						bool bigEndian = (enc == 2);
						if (p[textStart] == 0xFF && p[textStart + 1] == 0xFE) {
							bigEndian = false;
							textStart += 2;
						}
						else if (p[textStart] == 0xFE && p[textStart + 1] == 0xFF) {
							bigEndian = true;
							textStart += 2;
						}

						size_t wcharCount = (fsize - textStart) / 2;
						std::wstring wstr;
						wstr.reserve(wcharCount);
						for (size_t i = 0; i < wcharCount; ++i) {
							wchar_t ch = bigEndian
								? static_cast<wchar_t>((p[textStart + i * 2] << 8) | p[textStart + i * 2 + 1])
								: static_cast<wchar_t>(p[textStart + i * 2] | (p[textStart + i * 2 + 1] << 8));
							if (ch != 0) wstr.push_back(ch);
						}
						extractedLyrics = wstr.c_str();
					}
				}
				else {
					while (textStart < fsize && p[textStart] != 0) textStart++;
					if (textStart < fsize) textStart++;

					if (textStart < fsize) {
						std::string raw(reinterpret_cast<const char*>(&p[textStart]), fsize - textStart);
						if (enc == 3) {
							extractedLyrics = FromUtf8(raw.c_str());
						}
						else {
							int wlen = MultiByteToWideChar(1252, 0, raw.c_str(), -1, NULL, 0);
							if (wlen > 0) {
								MultiByteToWideChar(1252, 0, raw.c_str(), -1, extractedLyrics.GetBuffer(wlen), wlen);
								extractedLyrics.ReleaseBuffer();
							}
						}
					}
				}
				break;
			}
			pos += 10 + fsize;
		}
	}
	// 2. FLAC: VORBIS_COMMENT (Blocktyp 4) nach LYRICS= oder UNSYNCEDLYRICS= durchsuchen
	else if (IsFlacFile(audioPath) && strncmp(reinterpret_cast<char*>(data.data()), "fLaC", 4) == 0) {
		size_t pos = 4;
		bool isLast = false;
		while (!isLast && pos + 4 <= data.size()) {
			isLast = (data[pos] & 0x80) != 0;
			unsigned char bType = data[pos] & 0x7F;
			uint32_t bSize = (static_cast<uint32_t>(data[pos + 1]) << 16) |
				(static_cast<uint32_t>(data[pos + 2]) << 8) |
				static_cast<uint32_t>(data[pos + 3]);
			pos += 4;
			if (pos + bSize > data.size()) break;

			if (bType == 4 && bSize >= 8) {
				size_t cPos = pos;
				uint32_t vLen = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
				cPos += 4 + vLen;
				if (cPos + 4 <= pos + bSize) {
					uint32_t count = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
					cPos += 4;
					for (uint32_t i = 0; i < count && cPos + 4 <= pos + bSize; ++i) {
						uint32_t len = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
						cPos += 4;
						if (cPos + len > pos + bSize) break;
						std::string entry(reinterpret_cast<char*>(&data[cPos]), len);
						cPos += len;

						size_t eq = entry.find('=');
						if (eq != std::string::npos) {
							std::string key = entry.substr(0, eq);
							for (size_t k = 0; k < key.size(); ++k) {
								if (key[k] >= 'a' && key[k] <= 'z') key[k] -= 32;
							}
							if (key == "LYRICS" || key == "UNSYNCEDLYRICS" || key == "SYNCEDLYRICS") {
								extractedLyrics = FromUtf8(entry.substr(eq + 1).c_str());
								break;
							}
						}
					}
				}
				break;
			}
			pos += bSize;
		}
	}
	// 3. M4A: Atom "\xA9lyr" auslesen
	else if (IsM4aFile(audioPath)) {
		for (size_t i = 0; i + 24 < data.size(); ++i) {
			if (data[i + 4] == 0xA9 && data[i + 5] == 'l' && data[i + 6] == 'y' && data[i + 7] == 'r') {
				uint32_t atomSz = (static_cast<uint32_t>(data[i]) << 24) | (static_cast<uint32_t>(data[i + 1]) << 16) |
					(static_cast<uint32_t>(data[i + 2]) << 8) | static_cast<uint32_t>(data[i + 3]);
				if (atomSz > 24 && i + atomSz <= data.size() && memcmp(&data[i + 12], "data", 4) == 0) {
					std::string utf8(reinterpret_cast<char*>(&data[i + 24]), atomSz - 24);
					extractedLyrics = FromUtf8(utf8.c_str());
					break;
				}
			}
		}
	}

	// Gefundene Zeilen ausbruchsicher in m_lyrics und m_listLyrics übertragen
	m_listLyrics.SetRedraw(FALSE);
	m_listLyrics.ResetContent();

	if (!extractedLyrics.IsEmpty()) {
		int curPos = 0;
		while (curPos != -1 && curPos < extractedLyrics.GetLength()) {
			int prevPos = curPos;
			CString line = extractedLyrics.Tokenize(L"\r\n", curPos);
			if (curPos == prevPos) break;

			CString trimmed = line;
			trimmed.Trim();
			if (!trimmed.IsEmpty()) {
				decltype(m_lyrics)::value_type entry;
				entry.timeMs = -1;
				entry.text = trimmed;

				if (trimmed.GetLength() >= 7 && trimmed[0] == L'[') {
					int closePos = trimmed.Find(L']');
					if (closePos >= 4 && closePos <= 12) {
						CString tag = trimmed.Mid(1, closePos - 1);
						int colon = tag.Find(L':');
						bool startsWithDigit = (tag[0] >= L'0' && tag[0] <= L'9');
						if (colon > 0 && startsWithDigit) {
							int mins = _wtoi(tag.Left(colon));
							double secs = _wtof(tag.Mid(colon + 1));
							entry.timeMs = static_cast<long>(mins * 60000.0 + secs * 1000.0 + 0.5);
							entry.text = trimmed.Mid(closePos + 1);
							entry.text.TrimLeft();
						}
					}
				}

				m_lyrics.push_back(entry);
				if (entry.timeMs >= 0) {
					m_listLyrics.AddString(FormatLrcTimestamp(entry.timeMs) + L" " + entry.text);
				}
				else {
					m_listLyrics.AddString(entry.text);
				}
			}
		}
	}

	m_listLyrics.SetRedraw(TRUE);
	m_listLyrics.Invalidate(TRUE);
}



void CLyricsPlayerDlg::ClearTreeAndMemory() {
	m_treeMusic.SetRedraw(FALSE);

	HTREEITEM hArtist = m_treeMusic.GetRootItem();
	while (hArtist != NULL) {
		HTREEITEM hAlbum = m_treeMusic.GetChildItem(hArtist);
		while (hAlbum != NULL) {
			HTREEITEM hTrack = m_treeMusic.GetChildItem(hAlbum);
			while (hTrack != NULL) {
				CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
				if (pPath != nullptr) {
					delete pPath;
				}
				hTrack = m_treeMusic.GetNextSiblingItem(hTrack);
			}
			hAlbum = m_treeMusic.GetNextSiblingItem(hAlbum);
		}
		hArtist = m_treeMusic.GetNextSiblingItem(hArtist);
	}

	m_treeMusic.DeleteAllItems();
	m_hPlayingItem = NULL;
	m_hLiveArtist = NULL;
	m_hLiveAlbum = NULL;
	m_liveLastArtist.Empty();
	m_liveLastAlbum.Empty();
	m_liveLastTitle.Empty();

	m_treeMusic.SetRedraw(TRUE);
}




void CLyricsPlayerDlg::LoadAnimatedSpinnerGif(UINT nResourceID) {
	for (size_t i = 0; i < m_spinnerFrames.size(); ++i) {
		if (m_spinnerFrames[i] != NULL) DeleteObject(m_spinnerFrames[i]);
	}
	m_spinnerFrames.clear();
	m_spinnerCurrentFrame = 0;

	HRSRC hRes = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(nResourceID), L"GIF");
	if (!hRes) return;

	DWORD resSize = SizeofResource(AfxGetResourceHandle(), hRes);
	HGLOBAL hResData = LoadResource(AfxGetResourceHandle(), hRes);
	if (!hResData || resSize == 0) return;

	void* pSrc = LockResource(hResData);
	if (!pSrc) return;

	IWICImagingFactory* pFactory = nullptr;
	HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory1, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory));
	if (hr == CO_E_NOTINITIALIZED) {
		CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
		hr = CoCreateInstance(CLSID_WICImagingFactory1, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory));
	}
	if (FAILED(hr) || pFactory == nullptr) {
		return;
	}

	IWICStream* pWicStream = nullptr;
	if (SUCCEEDED(pFactory->CreateStream(&pWicStream))) {
		if (SUCCEEDED(pWicStream->InitializeFromMemory(reinterpret_cast<BYTE*>(pSrc), resSize))) {
			IWICBitmapDecoder* pDecoder = nullptr;
			if (SUCCEEDED(pFactory->CreateDecoderFromStream(pWicStream, NULL, WICDecodeMetadataCacheOnLoad, &pDecoder))) {
				UINT frameCount = 0;
				pDecoder->GetFrameCount(&frameCount);

				// Gesamtgröße des GIFs bestimmen (für Frame-Compositing bei Teil-Updates)
				UINT canvasW = 0, canvasH = 0;
				if (frameCount > 0) {
					IWICBitmapFrameDecode* pFirstFrame = nullptr;
					if (SUCCEEDED(pDecoder->GetFrame(0, &pFirstFrame))) {
						pFirstFrame->GetSize(&canvasW, &canvasH);
						pFirstFrame->Release();
					}
				}

				if (canvasW > 0 && canvasH > 0) {
					std::vector<BYTE> canvasBuffer(canvasW * canvasH * 4, 0);

					for (UINT i = 0; i < frameCount; ++i) {
						IWICBitmapFrameDecode* pFrame = nullptr;
						if (SUCCEEDED(pDecoder->GetFrame(i, &pFrame))) {
							// Offset und Disposal-Methode des Einzelbildes auslesen
							UINT left = 0, top = 0, fw = 0, fh = 0;
							pFrame->GetSize(&fw, &fh);
							BYTE disposal = 0;

							IWICMetadataQueryReader* pMeta = nullptr;
							if (SUCCEEDED(pFrame->GetMetadataQueryReader(&pMeta))) {
								PROPVARIANT propVal;
								PropVariantInit(&propVal);
								if (SUCCEEDED(pMeta->GetMetadataByName(L"/imgdesc/Left", &propVal)) && propVal.vt == VT_UI2) {
									left = propVal.uiVal;
								}
								PropVariantClear(&propVal);

								if (SUCCEEDED(pMeta->GetMetadataByName(L"/imgdesc/Top", &propVal)) && propVal.vt == VT_UI2) {
									top = propVal.uiVal;
								}
								PropVariantClear(&propVal);

								if (SUCCEEDED(pMeta->GetMetadataByName(L"/grctlext/Disposal", &propVal)) && propVal.vt == VT_UI1) {
									disposal = propVal.bVal;
								}
								PropVariantClear(&propVal);
								pMeta->Release();
							}

							std::vector<BYTE> prevCanvas = canvasBuffer;

							IWICFormatConverter* pConverter = nullptr;
							if (SUCCEEDED(pFactory->CreateFormatConverter(&pConverter))) {
								if (SUCCEEDED(pConverter->Initialize(pFrame, GUID_WICPixelFormat32bppPBGRA,
									WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom))) {

									std::vector<BYTE> frameBuf(fw * fh * 4);
									if (SUCCEEDED(pConverter->CopyPixels(NULL, fw * 4, static_cast<UINT>(frameBuf.size()), frameBuf.data()))) {
										// Frame per Alpha-Blending auf das Gesamt-Canvas zeichnen
										for (UINT y = 0; y < fh && (top + y) < canvasH; ++y) {
											for (UINT x = 0; x < fw && (left + x) < canvasW; ++x) {
												const BYTE* srcPx = &frameBuf[(y * fw + x) * 4];
												BYTE* dstPx = &canvasBuffer[((top + y) * canvasW + (left + x)) * 4];

												BYTE srcA = srcPx[3];
												if (srcA == 255) {
													dstPx[0] = srcPx[0];
													dstPx[1] = srcPx[1];
													dstPx[2] = srcPx[2];
													dstPx[3] = 255;
												}
												else if (srcA > 0) {
													UINT invA = 255 - srcA;
													dstPx[0] = static_cast<BYTE>(srcPx[0] + (dstPx[0] * invA) / 255);
													dstPx[1] = static_cast<BYTE>(srcPx[1] + (dstPx[1] * invA) / 255);
													dstPx[2] = static_cast<BYTE>(srcPx[2] + (dstPx[2] * invA) / 255);
													dstPx[3] = static_cast<BYTE>(srcA + (dstPx[3] * invA) / 255);
												}
											}
										}

										// Fertiges Gesamtbild als 32-Bit HBITMAP sichern
										BITMAPINFO bmi = { 0 };
										bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
										bmi.bmiHeader.biWidth = static_cast<LONG>(canvasW);
										bmi.bmiHeader.biHeight = -static_cast<LONG>(canvasH);
										bmi.bmiHeader.biPlanes = 1;
										bmi.bmiHeader.biBitCount = 32;
										bmi.bmiHeader.biCompression = BI_RGB;

										void* pBits = nullptr;
										HDC hdcScreen = ::GetDC(NULL);
										HBITMAP hBmp = CreateDIBSection(hdcScreen, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0);
										::ReleaseDC(NULL, hdcScreen);

										if (hBmp != NULL && pBits != nullptr) {
											memcpy(pBits, canvasBuffer.data(), canvasBuffer.size());
											m_spinnerFrames.push_back(hBmp);
										}
									}
								}
								pConverter->Release();
							}

							// Disposal-Methode des GIF-Frames für das nächste Bild anwenden
							if (disposal == 2) {
								// Bereich auf transparent zurücksetzen
								for (UINT y = 0; y < fh && (top + y) < canvasH; ++y) {
									for (UINT x = 0; x < fw && (left + x) < canvasW; ++x) {
										BYTE* dstPx = &canvasBuffer[((top + y) * canvasW + (left + x)) * 4];
										dstPx[0] = dstPx[1] = dstPx[2] = dstPx[3] = 0;
									}
								}
							}
							else if (disposal == 3) {
								// Vorherigen Zustand wiederherstellen
								canvasBuffer = prevCanvas;
							}

							pFrame->Release();
						}
					}
				}
				pDecoder->Release();
			}
		}
		pWicStream->Release();
	}
	pFactory->Release();
}


void CLyricsPlayerDlg::DrawSpinnerFrame(CDC& dc, const CRect& rect) {
	int w = rect.Width();
	int h = rect.Height();
	if (w <= 0 || h <= 0) return;

	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap memBmp;
	memBmp.CreateCompatibleBitmap(&dc, w, h);
	CBitmap* pOldBmp = memDC.SelectObject(&memBmp);

	memDC.FillSolidRect(0, 0, w, h, COLOR_BG_MAIN);

	Gdiplus::Graphics g(memDC.GetSafeHdc());
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

	bool isSpinning = (m_activeDownloadCount > 0) || (GetTickCount64() < m_spinnerMinEndTime);

	float cx = w / 2.0f;
	float cy = h / 2.0f;
	float radius = (std::min)(w, h) * 0.36f;
	float dotR = (std::min)(w, h) * 0.09f;
	if (dotR < 1.3f) dotR = 1.3f;

	const int numDots = 12;
	for (int i = 0; i < numDots; ++i) {
		double angle = (i * 2.0 * 3.14159265358979323846) / numDots;
		float dx = cx + static_cast<float>(cos(angle)) * radius - dotR;
		float dy = cy + static_cast<float>(sin(angle)) * radius - dotR;

		BYTE alpha = 55;
		Gdiplus::Color dotColor(alpha, 120, 120, 120); // Ruhezustand: dezent grau

		if (isSpinning) {
			int dist = (static_cast<int>(m_spinnerCurrentFrame % numDots) - i + numDots) % numDots;
			alpha = static_cast<BYTE>(255 - (dist * 18));
			if (alpha < 40) alpha = 40;
			dotColor = Gdiplus::Color(alpha, 0, 110, 220); // Aktiv: leuchtendes Blau
		}

		Gdiplus::SolidBrush brush(dotColor);
		g.FillEllipse(&brush, dx, dy, dotR * 2.0f, dotR * 2.0f);
	}

	dc.BitBlt(rect.left, rect.top, w, h, &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
}




void CLyricsPlayerDlg::NotifyDownloadStarted() {
	long count = InterlockedIncrement(&m_activeDownloadCount);
	m_spinnerMinEndTime = GetTickCount64() + 1500;
	if (count == 1) {
		SetTimer(5, 70, NULL); // Kein Reset von m_spinnerCurrentFrame
	}
}



void CLyricsPlayerDlg::NotifyDownloadFinished() {
	long count = InterlockedDecrement(&m_activeDownloadCount);
	if (count <= 0) {
		m_activeDownloadCount = 0;
		KillTimer(5);

		// Zurück auf statisches Frame 0 zeichnen
		if (m_picSpinner.GetSafeHwnd()) {
			CRect rc;
			m_picSpinner.GetWindowRect(&rc);
			ScreenToClient(&rc);
			CClientDC dc(this);
			DrawSpinnerFrame(dc, rc);
		}
	}
}




BOOL CLyricsPlayerDlg::OnEraseBkgnd(CDC* pDC) {
	return TRUE; // OnPaint() zeichnet den kompletten Hintergrund flackerfrei selbst
}


static int CALLBACK EnumWindowsFontsProc(const LOGFONT* lpelfe, const TEXTMETRIC* lpntme, DWORD FontType, LPARAM lParam) {
	// Vertikale "@" - Fonts ausblenden & nur TrueType/OpenType-Systemfonts auflisten
	if (lpelfe->lfFaceName[0] == L'@') return 1;
	if ((FontType & TRUETYPE_FONTTYPE) == 0) return 1;

	std::set<std::wstring>* pFontSet = reinterpret_cast<std::set<std::wstring>*>(lParam);
	pFontSet->insert(lpelfe->lfFaceName);
	return 1;
}

void CLyricsPlayerDlg::PopulateLyricsFontControls() {
	if (!m_cmbLyricsFont.GetSafeHwnd() || !m_cmbLyricsSize.GetSafeHwnd()) return;

	// 1. Alle installierten Windows-TrueType-Fonts sammeln (duplikatfrei & alphabetisch)
	std::set<std::wstring> fontNames;
	CClientDC dc(this);
	LOGFONT lf = { 0 };
	lf.lfCharSet = DEFAULT_CHARSET;
	EnumFontFamiliesEx(dc.GetSafeHdc(), &lf, EnumWindowsFontsProc, reinterpret_cast<LPARAM>(&fontNames), 0);

	m_cmbLyricsFont.ResetContent();
	for (const auto& name : fontNames) {
		m_cmbLyricsFont.AddString(name.c_str());
	}

	int fontIdx = m_cmbLyricsFont.FindStringExact(-1, m_lyricsFontName);
	if (fontIdx == CB_ERR) fontIdx = m_cmbLyricsFont.FindStringExact(-1, L"Segoe UI");
	if (fontIdx != CB_ERR) m_cmbLyricsFont.SetCurSel(fontIdx);

	// 2. Punktgrößen befüllen
	m_cmbLyricsSize.ResetContent();
	const int sizes[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36 };
	int selSizeIdx = 3; // Standard: 11 pt
	for (int i = 0; i < _countof(sizes); ++i) {
		CString s;
		s.Format(L"%d", sizes[i]);
		m_cmbLyricsSize.AddString(s);
		if (sizes[i] == m_lyricsFontSize) {
			selSizeIdx = i;
		}
	}
	m_cmbLyricsSize.SetCurSel(selSizeIdx);

	// 3. Checkboxen setzen & Schrift sofort anwenden
	m_chkLyricsBold.SetCheck(m_bLyricsBold ? BST_CHECKED : BST_UNCHECKED);
	m_chkLyricsItalic.SetCheck(m_bLyricsItalic ? BST_CHECKED : BST_UNCHECKED);

	m_listLyrics.SetLyricsFont(m_lyricsFontName, m_lyricsFontSize, m_bLyricsBold, m_bLyricsItalic);
}

void CLyricsPlayerDlg::ApplyAndSaveLyricsFont() {
	int fIdx = m_cmbLyricsFont.GetCurSel();
	if (fIdx != CB_ERR) m_cmbLyricsFont.GetLBText(fIdx, m_lyricsFontName);

	int sIdx = m_cmbLyricsSize.GetCurSel();
	if (sIdx != CB_ERR) {
		CString sizeStr;
		m_cmbLyricsSize.GetLBText(sIdx, sizeStr);
		m_lyricsFontSize = _wtoi(sizeStr);
	}

	m_bLyricsBold = (m_chkLyricsBold.GetCheck() == BST_CHECKED);
	m_bLyricsItalic = (m_chkLyricsItalic.GetCheck() == BST_CHECKED);

	m_listLyrics.SetLyricsFont(m_lyricsFontName, m_lyricsFontSize, m_bLyricsBold, m_bLyricsItalic);
	SaveIniAppearanceSettings();
}

void CLyricsPlayerDlg::OnCbnSelchangeComboLyricsFont() { ApplyAndSaveLyricsFont(); }
void CLyricsPlayerDlg::OnCbnSelchangeComboLyricsSize() { ApplyAndSaveLyricsFont(); }
void CLyricsPlayerDlg::OnBnClickedChkLyricsBold() { ApplyAndSaveLyricsFont(); }
void CLyricsPlayerDlg::OnBnClickedChkLyricsItalic() { ApplyAndSaveLyricsFont(); }



HTREEITEM CLyricsPlayerDlg::GetRandomTrackItemFromTree() {
	std::vector<HTREEITEM> allTracks;

	HTREEITEM hArtist = m_treeMusic.GetRootItem();
	while (hArtist != NULL) {
		HTREEITEM hAlbum = m_treeMusic.GetChildItem(hArtist);
		while (hAlbum != NULL) {
			HTREEITEM hTrack = m_treeMusic.GetChildItem(hAlbum);
			while (hTrack != NULL) {
				CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hTrack));
				if (pPath != nullptr && !pPath->IsEmpty()) {
					allTracks.push_back(hTrack);
				}
				hTrack = m_treeMusic.GetNextSiblingItem(hTrack);
			}
			hAlbum = m_treeMusic.GetNextSiblingItem(hAlbum);
		}
		hArtist = m_treeMusic.GetNextSiblingItem(hArtist);
	}

	if (allTracks.empty()) return NULL;
	if (allTracks.size() == 1) return allTracks[0];

	static bool seeded = false;
	if (!seeded) {
		srand(static_cast<unsigned int>(GetTickCount()));
		seeded = true;
	}

	// Zufälligen Track wählen (möglichst nicht direkt denselben Song zweimal hintereinander)
	HTREEITEM hPick = NULL;
	for (int tries = 0; tries < 5; ++tries) {
		size_t idx = static_cast<size_t>(rand()) % allTracks.size();
		hPick = allTracks[idx];
		if (hPick != m_hPlayingItem) break;
	}
	return hPick;
}




void CLyricsPlayerDlg::OnCbnSelchangeComboPlayMode() {
	if (!m_cmbPlayMode.GetSafeHwnd()) return;

	int idx = m_cmbPlayMode.GetCurSel();
	if (idx == CB_ERR) return;

	CString modeStr;
	m_cmbPlayMode.GetLBText(idx, modeStr);

	if (modeStr.CompareNoCase(L"Shuffle") == 0) {
		HTREEITEM hRandTrack = GetRandomTrackItemFromTree();
		if (hRandTrack != NULL) {
			HTREEITEM hAlb = m_treeMusic.GetParentItem(hRandTrack);
			HTREEITEM hArt = (hAlb != NULL) ? m_treeMusic.GetParentItem(hAlb) : NULL;
			if (hArt != NULL) m_treeMusic.Expand(hArt, TVE_EXPAND);
			if (hAlb != NULL) m_treeMusic.Expand(hAlb, TVE_EXPAND);

			m_treeMusic.EnsureVisible(hRandTrack);
			m_treeMusic.SelectItem(hRandTrack); // Startet Wiedergabe, Cover & Lyrics sofort
		}
	}
}



CString CLyricsPlayerDlg::GetLastDbConfigIniPath() {
	wchar_t exePath[MAX_PATH] = { 0 };
	GetModuleFileName(NULL, exePath, MAX_PATH);
	fs::path iniPath = fs::path(exePath).parent_path() / L"LyricsPlayer.ini";
	return CString(iniPath.c_str());
}

CString CLyricsPlayerDlg::LoadLastDatabasePath() {
	CString iniPath = GetLastDbConfigIniPath();
	wchar_t savedDb[MAX_PATH] = { 0 };
	GetPrivateProfileString(L"Database", L"LastDbPath", L"", savedDb, MAX_PATH, iniPath);

	CString result = savedDb;
	result.Trim();
	if (!result.IsEmpty()) {
		return result;
	}

	// Standard-Datenbank im Programmordner, falls noch keine andere gewählt wurde
	wchar_t exePath[MAX_PATH] = { 0 };
	GetModuleFileName(NULL, exePath, MAX_PATH);
	fs::path defaultDb = fs::path(exePath).parent_path() / L"MusicLibrary.db";
	return CString(defaultDb.c_str());
}

void CLyricsPlayerDlg::SaveLastDatabasePath(const CString& dbPath) {
	CString iniPath = GetLastDbConfigIniPath();
	WritePrivateProfileString(L"Database", L"LastDbPath", dbPath, iniPath);
}


void CLyricsPlayerDlg::OnBnClickedBtnOpenDb() {
	if (m_pWorkerThread != nullptr) {
		AfxMessageBox(L"Bitte warten, bis der laufende Scan- oder Ladevorgang abgeschlossen ist.", MB_ICONINFORMATION);
		return;
	}

	// Aktuellen Datenbank-Ordner als Startverzeichnis für den Dialog nehmen
	CString currentDbWide = FromUtf8(m_dbPathUtf8.c_str());
	fs::path curDir = fs::path(currentDbWide.GetString()).parent_path();

	// Wichtig: Kein OFN_FILEMUSTEXIST, damit auch ein neuer Datenbankname eingegeben werden kann!
	CFileDialog fileDlg(
		TRUE,
		L"db",
		NULL,
		OFN_HIDEREADONLY | OFN_PATHMUSTEXIST,
		L"SQLite Datenbank (*.db)|*.db|Alle Dateien (*.*)|*.*||",
		this
		);
	fileDlg.m_ofn.lpstrTitle = L"Musikdatenbank öffnen oder neu anlegen";
	if (!curDir.empty()) {
		fileDlg.m_ofn.lpstrInitialDir = curDir.c_str();
	}

	if (fileDlg.DoModal() != IDOK) {
		return;
	}

	CString chosenPath = fileDlg.GetPathName();
	chosenPath.Trim();
	if (chosenPath.IsEmpty()) return;

	// Sicherstellen, dass die Datei auf .db endet
	fs::path pChosen(chosenPath.GetString());
	if (!pChosen.has_extension()) {
		pChosen.replace_extension(L".db");
		chosenPath = pChosen.c_str();
	}

	std::error_code ec;
	bool isExistingDb = (fs::exists(pChosen, ec) && fs::is_regular_file(pChosen, ec) && fs::file_size(pChosen, ec) > 0);

	// 1. Laufende Wiedergabe stoppen & UI-Felder zurücksetzen
	OnBnClickedBtnStop();
	ClearId3Edits();
	m_lyrics.clear();
	m_listLyrics.ResetContent();
	m_listLyrics.Invalidate(FALSE);
	UpdateLrcEditorButtonStates();

	// 2. TreeView komplett löschen
	ClearTreeAndMemory();

	// 3. Neue Datenbank aktiv setzen & für den nächsten Neustart merken
	m_dbPathUtf8 = ToUtf8(chosenPath);
	SaveLastDatabasePath(chosenPath);

	// Tabellen (Tracks & Settings) sicherstellen (legt bei neuer .db eine leere Datenbank an)
	InitDatabase();

	if (isExistingDb) {
		// Existierende Datenbank in den TreeView einlesen
		if (GetDlgItem(IDC_BTN_OPEN_DB)) GetDlgItem(IDC_BTN_OPEN_DB)->EnableWindow(FALSE);
		LoadTreeFromDatabase();
	}
	else {
		// Neue, leere Datenbank -> TreeView bleibt leer, Statistik auf 0 aktualisieren
		UpdateLibraryStats();
		CString msg;
		msg.Format(L"Neue Datenbank wurde angelegt:\n%s", chosenPath);
		AfxMessageBox(msg, MB_ICONINFORMATION);
	}
}







void CLyricsPlayerDlg::LoadIniAppearanceSettings() {
	CString iniPath = GetLastDbConfigIniPath();

	// 1. Transparenz (Default: 0.05f)
	wchar_t alphaBuf[32] = { 0 };
	GetPrivateProfileString(L"LyricsAppearance", L"WatermarkAlpha", L"0.05", alphaBuf, 32, iniPath);
	float loadedAlpha = static_cast<float>(_wtof(alphaBuf));
	if (loadedAlpha < 0.0f) loadedAlpha = 0.0f;
	if (loadedAlpha > 1.0f) loadedAlpha = 1.0f;
	m_watermarkAlpha = loadedAlpha;

	// 2. Schriftart, Punktgröße, Bold & Italic aus INI laden
	wchar_t fontBuf[LF_FACESIZE] = { 0 };
	GetPrivateProfileString(L"LyricsAppearance", L"FontName", L"Segoe UI", fontBuf, LF_FACESIZE, iniPath);
	CString loadedFont = fontBuf;
	loadedFont.Trim();
	if (!loadedFont.IsEmpty()) {
		m_lyricsFontName = loadedFont;
	}

	int loadedSize = GetPrivateProfileInt(L"LyricsAppearance", L"FontSize", 11, iniPath);
	if (loadedSize >= 6 && loadedSize <= 72) {
		m_lyricsFontSize = loadedSize;
	}

	m_bLyricsBold = (GetPrivateProfileInt(L"LyricsAppearance", L"FontBold", 0, iniPath) != 0);
	m_bLyricsItalic = (GetPrivateProfileInt(L"LyricsAppearance", L"FontItalic", 0, iniPath) != 0);

	// 3. Online-Checkboxen aus INI laden (Default = 1 / gesetzt für alle vier)
	bool useItunes = (GetPrivateProfileInt(L"OnlineSources", L"UseItunes", 1, iniPath) != 0);
	bool useMusicBrainz = (GetPrivateProfileInt(L"OnlineSources", L"UseMusicBrainz", 1, iniPath) != 0);
	bool useDeezer = (GetPrivateProfileInt(L"OnlineSources", L"UseDeezer", 1, iniPath) != 0);
	bool useLrcGet = (GetPrivateProfileInt(L"OnlineSources", L"UseLrcGet", 1, iniPath) != 0);

	if (m_chkItunes.GetSafeHwnd())      m_chkItunes.SetCheck(useItunes ? BST_CHECKED : BST_UNCHECKED);
	if (m_chkMusicBrainz.GetSafeHwnd()) m_chkMusicBrainz.SetCheck(useMusicBrainz ? BST_CHECKED : BST_UNCHECKED);
	if (m_chkDeezer.GetSafeHwnd())      m_chkDeezer.SetCheck(useDeezer ? BST_CHECKED : BST_UNCHECKED);
	if (m_chkLrcGet.GetSafeHwnd())      m_chkLrcGet.SetCheck(useLrcGet ? BST_CHECKED : BST_UNCHECKED);

	// 4. Slider-Bereich (0..255) und aktuelle Position setzen + ListBox aktualisieren
	if (m_sliderWatermarkAlpha.GetSafeHwnd()) {
		m_sliderWatermarkAlpha.SetRange(0, 255);
		int sliderPos = static_cast<int>(m_watermarkAlpha * 255.0f + 0.5f);
		m_sliderWatermarkAlpha.SetPos(sliderPos);
	}
	m_listLyrics.SetWatermarkAlpha(m_watermarkAlpha);
}

void CLyricsPlayerDlg::SaveIniAppearanceSettings() {
	CString iniPath = GetLastDbConfigIniPath();

	CString alphaStr, sizeStr;
	alphaStr.Format(L"%.4f", m_watermarkAlpha);
	sizeStr.Format(L"%d", m_lyricsFontSize);

	WritePrivateProfileString(L"LyricsAppearance", L"WatermarkAlpha", alphaStr, iniPath);
	WritePrivateProfileString(L"LyricsAppearance", L"FontName", m_lyricsFontName, iniPath);
	WritePrivateProfileString(L"LyricsAppearance", L"FontSize", sizeStr, iniPath);
	WritePrivateProfileString(L"LyricsAppearance", L"FontBold", m_bLyricsBold ? L"1" : L"0", iniPath);
	WritePrivateProfileString(L"LyricsAppearance", L"FontItalic", m_bLyricsItalic ? L"1" : L"0", iniPath);

	// Online-Checkboxen ebenfalls in der INI speichern
	if (m_chkItunes.GetSafeHwnd()) {
		WritePrivateProfileString(L"OnlineSources", L"UseItunes", (m_chkItunes.GetCheck() == BST_CHECKED) ? L"1" : L"0", iniPath);
	}
	if (m_chkMusicBrainz.GetSafeHwnd()) {
		WritePrivateProfileString(L"OnlineSources", L"UseMusicBrainz", (m_chkMusicBrainz.GetCheck() == BST_CHECKED) ? L"1" : L"0", iniPath);
	}
	if (m_chkDeezer.GetSafeHwnd()) {
		WritePrivateProfileString(L"OnlineSources", L"UseDeezer", (m_chkDeezer.GetCheck() == BST_CHECKED) ? L"1" : L"0", iniPath);
	}
	if (m_chkLrcGet.GetSafeHwnd()) {
		WritePrivateProfileString(L"OnlineSources", L"UseLrcGet", (m_chkLrcGet.GetCheck() == BST_CHECKED) ? L"1" : L"0", iniPath);
	}
}





// Handler:
LRESULT CLyricsPlayerDlg::OnNetActivity(WPARAM wParam, LPARAM lParam) {
	if (wParam == 1) {
		NotifyDownloadStarted();
	}
	else {
		NotifyDownloadFinished();
	}
	return 0;
}



// Implementierung:
void CLyricsPlayerDlg::OnClose() {
	if (m_isDbWriting) {
		AfxMessageBox(L"Datenbank Prozess am laufen! Bitte warten Sie bis das vollständig ist.", MB_ICONWARNING);
		return;
	}

	// Falls nur das Einlesen der DB läuft -> Thread sauber stoppen und Schließen erlauben
	if (m_pWorkerThread != nullptr) {
		m_bCancelThread = true;
		m_eventBatchDone.SetEvent();
	}
	CDialogEx::OnClose();
}

void CLyricsPlayerDlg::OnCancel() {
	if (m_isDbWriting) {
		AfxMessageBox(L"Datenbank Prozess am laufen! Bitte warten Sie bis das vollständig ist.", MB_ICONWARNING);
		return;
	}

	if (m_pWorkerThread != nullptr) {
		m_bCancelThread = true;
		m_eventBatchDone.SetEvent();
	}
	CDialogEx::OnCancel();
}


void CLyricsPlayerDlg::OnBnClickedOnlineSourceCheck() {
	SaveIniAppearanceSettings();
}


void CLyricsPlayerDlg::CancelDatabaseLoad() {
	m_bCancelThread = true;
	m_eventBatchDone.SetEvent();
}





CCoverPreviewDlg::CCoverPreviewDlg(Gdiplus::Image* pImage)
	: m_pImg(pImage), m_bClosed(false) {
}

CCoverPreviewDlg::~CCoverPreviewDlg() {
}

void CCoverPreviewDlg::ShowModalCentered(CWnd* pParent) {
	if (m_pImg == nullptr || m_pImg->GetLastStatus() != Gdiplus::Ok) return;

	int origW = static_cast<int>(m_pImg->GetWidth());
	int origH = static_cast<int>(m_pImg->GetHeight());
	if (origW <= 0 || origH <= 0) return;

	// Arbeitsbereich (WorkArea) des aktuellen Monitors ermitteln (ohne Taskleiste)
	HMONITOR hMon = MonitorFromWindow(pParent ? pParent->GetSafeHwnd() : NULL, MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(hMon, &mi);

	int maxW = static_cast<int>((mi.rcWork.right - mi.rcWork.left) * 0.90);
	int maxH = static_cast<int>((mi.rcWork.bottom - mi.rcWork.top) * 0.90);

	// Originalgröße beibehalten, aber proportional auf Monitorgröße begrenzen
	double scale = 1.0;
	if (origW > maxW || origH > maxH) {
		double scaleW = static_cast<double>(maxW) / origW;
		double scaleH = static_cast<double>(maxH) / origH;
		scale = (scaleW < scaleH) ? scaleW : scaleH;
	}

	int clientW = static_cast<int>(origW * scale + 0.5);
	int clientH = static_cast<int>(origH * scale + 0.5);

	DWORD dwStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
	DWORD dwExStyle = WS_EX_DLGMODALFRAME;

	CRect winRect(0, 0, clientW, clientH);
	AdjustWindowRectEx(&winRect, dwStyle, FALSE, dwExStyle);

	int winW = winRect.Width();
	int winH = winRect.Height();
	int posX = mi.rcWork.left + ((mi.rcWork.right - mi.rcWork.left) - winW) / 2;
	int posY = mi.rcWork.top + ((mi.rcWork.bottom - mi.rcWork.top) - winH) / 2;

	CString wndClass = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW), (HBRUSH)GetStockObject(BLACK_BRUSH), NULL);
	if (!CreateEx(dwExStyle, wndClass, L"Album-Cover (Klick oder ESC zum Schließen)", dwStyle, posX, posY, winW, winH, pParent ? pParent->GetSafeHwnd() : NULL, NULL)) {
		return;
	}

	if (pParent != nullptr) pParent->EnableWindow(FALSE);
	SetFocus();

	// Modale Nachrichtenschleife bis zum Schließen
	MSG msg;
	while (!m_bClosed && ::GetMessage(&msg, NULL, 0, 0)) {
		if (!PreTranslateMessage(&msg)) {
			::TranslateMessage(&msg);
			::DispatchMessage(&msg);
		}
	}

	if (pParent != nullptr) {
		pParent->EnableWindow(TRUE);
		pParent->SetForegroundWindow();
	}
	if (GetSafeHwnd()) DestroyWindow();
}

BOOL CCoverPreviewDlg::OnEraseBkgnd(CDC* pDC) {
	return TRUE;
}

void CCoverPreviewDlg::OnPaint() {
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	if (m_pImg != nullptr) {
		Gdiplus::Graphics g(dc.GetSafeHdc());
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		g.DrawImage(m_pImg, 0, 0, rc.Width(), rc.Height());
	}
}

void CCoverPreviewDlg::OnLButtonUp(UINT nFlags, CPoint point) {
	m_bClosed = true;
}

void CCoverPreviewDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {
	if (nChar == VK_ESCAPE || nChar == VK_RETURN || nChar == VK_SPACE) {
		m_bClosed = true;
		return;
	}
	CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}

void CCoverPreviewDlg::OnClose() {
	m_bClosed = true;
}




CTrackInfoDlg::CTrackInfoDlg(const std::vector<std::pair<CString, CString>>& fields)
	: m_fields(fields), m_scrollPos(0), m_maxScroll(0), m_bClosed(false) {
}

CTrackInfoDlg::~CTrackInfoDlg() {
	for (size_t i = 0; i < m_labels.size(); ++i) delete m_labels[i];
	for (size_t i = 0; i < m_edits.size(); ++i) delete m_edits[i];
}

void CTrackInfoDlg::ShowModalCentered(CWnd* pParent) {
	const int dlgW = 560;
	const int rowH = 28;
	const int headerPad = 14;
	const int footerH = 46;

	int contentH = static_cast<int>(m_fields.size()) * rowH + headerPad;
	int visibleContentH = (std::min)(contentH, 460);
	int clientH = visibleContentH + footerH;
	m_maxScroll = (std::max)(0, contentH - visibleContentH);

	DWORD dwStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE | (m_maxScroll > 0 ? WS_VSCROLL : 0);
	DWORD dwExStyle = WS_EX_DLGMODALFRAME;

	CRect winRect(0, 0, dlgW, clientH);
	AdjustWindowRectEx(&winRect, dwStyle, FALSE, dwExStyle);

	CRect parentRect;
	if (pParent) pParent->GetWindowRect(&parentRect);
	else SystemParametersInfo(SPI_GETWORKAREA, 0, &parentRect, 0);

	int posX = parentRect.left + (parentRect.Width() - winRect.Width()) / 2;
	int posY = parentRect.top + (parentRect.Height() - winRect.Height()) / 2;

	CString wndClass = AfxRegisterWndClass(0, ::LoadCursor(NULL, IDC_ARROW), (HBRUSH)(COLOR_BTNFACE + 1), NULL);
	if (!CreateEx(dwExStyle, wndClass, L"Datei- & Datenbank-Informationen", dwStyle,
		posX, posY, winRect.Width(), winRect.Height(), pParent ? pParent->GetSafeHwnd() : NULL, NULL)) {
		return;
	}

	m_font.CreatePointFont(90, L"Segoe UI");
	SetFont(&m_font);

	if (m_maxScroll > 0) {
		SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS, 0, contentH, static_cast<UINT>(visibleContentH), 0 };
		SetScrollInfo(SB_VERT, &si, TRUE);
	}

	for (size_t i = 0; i < m_fields.size(); ++i) {
		CStatic* pLbl = new CStatic();
		pLbl->Create(m_fields[i].first + L":", WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS, CRect(0, 0, 10, 10), this);
		pLbl->SetFont(&m_font);
		m_labels.push_back(pLbl);

		CEdit* pEdit = new CEdit();
		pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_READONLY, CRect(0, 0, 10, 10), this, 9000 + static_cast<UINT>(i));
		pEdit->SetFont(&m_font);
		pEdit->SetWindowText(m_fields[i].second);
		m_edits.push_back(pEdit);
	}

	m_btnClose.Create(L"Schließen", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
		CRect(dlgW - 115, clientH - 36, dlgW - 15, clientH - 10), this, IDC_INFO_DLG_CLOSE);
	m_btnClose.SetFont(&m_font);

	RepositionFields();

	if (pParent) pParent->EnableWindow(FALSE);
	SetFocus();

	MSG msg;
	while (!m_bClosed && ::GetMessage(&msg, NULL, 0, 0)) {
		if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
			m_bClosed = true;
			break;
		}
		::TranslateMessage(&msg);
		::DispatchMessage(&msg);
	}

	if (pParent) {
		pParent->EnableWindow(TRUE);
		pParent->SetForegroundWindow();
	}
	if (GetSafeHwnd()) DestroyWindow();
}

void CTrackInfoDlg::RepositionFields() {
	CRect rc;
	GetClientRect(&rc);
	const int rowH = 28;
	const int topPad = 12;
	const int labelW = 165;
	const int editX = 180;
	const int editW = rc.Width() - editX - 14;
	const int maxVisibleY = rc.Height() - 46;

	for (size_t i = 0; i < m_labels.size(); ++i) {
		int y = topPad + static_cast<int>(i) * rowH - m_scrollPos;
		bool visible = (y + 22 > 0 && y < maxVisibleY);

		m_labels[i]->MoveWindow(12, y + 3, labelW, 20, FALSE);
		m_edits[i]->MoveWindow(editX, y, editW, 22, FALSE);
		m_labels[i]->ShowWindow(visible ? SW_SHOW : SW_HIDE);
		m_edits[i]->ShowWindow(visible ? SW_SHOW : SW_HIDE);
	}
	Invalidate(TRUE);
}

BOOL CTrackInfoDlg::OnEraseBkgnd(CDC* pDC) {
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(&rc, GetSysColor(COLOR_BTNFACE));
	return TRUE;
}

void CTrackInfoDlg::OnPaint() {
	CPaintDC dc(this);
}

void CTrackInfoDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
	int newPos = m_scrollPos;
	switch (nSBCode) {
	case SB_LINEUP:      newPos -= 28; break;
	case SB_LINEDOWN:    newPos += 28; break;
	case SB_PAGEUP:      newPos -= 140; break;
	case SB_PAGEDOWN:    newPos += 140; break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: newPos = static_cast<int>(nPos); break;
	}
	newPos = (std::max)(0, (std::min)(m_maxScroll, newPos));
	if (newPos != m_scrollPos) {
		m_scrollPos = newPos;
		SetScrollPos(SB_VERT, m_scrollPos, TRUE);
		RepositionFields();
	}
}

BOOL CTrackInfoDlg::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) {
	if (m_maxScroll > 0) {
		OnVScroll(zDelta > 0 ? SB_LINEUP : SB_LINEDOWN, 0, nullptr);
		return TRUE;
	}
	return CWnd::OnMouseWheel(nFlags, zDelta, pt);
}

void CTrackInfoDlg::OnBnClickedClose() { m_bClosed = true; }
void CTrackInfoDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {
	if (nChar == VK_ESCAPE) { m_bClosed = true; return; }
	CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}
void CTrackInfoDlg::OnClose() { m_bClosed = true; }





// --- Sammelt alle Metadaten aus Datei (MP3/FLAC/OGG/M4A) & SQLite-DB ohne Dubletten ---
// --- Sammelt alle Metadaten aus Datei (MP3/FLAC/OGG/M4A) & SQLite-DB ohne Dubletten ---
std::vector<std::pair<CString, CString>> CLyricsPlayerDlg::CollectAllTrackInfoFields(const CString& audioPath) {
	std::vector<std::pair<CString, CString>> result;
	std::set<std::wstring> seenKeys;

	// Vereinheitlicht bekannte Tag-Namen, damit z.B. "TIT2", "TITLE" und DB-"Title" nicht doppelt erscheinen
	auto normalizeKey = [](const CString& rawKey) -> CString {
		CString k = rawKey;
		k.Trim();
		CString up = k;
		up.MakeUpper();

		if (up == L"TIT2" || up == L"TITLE" || up == L"©NAM") return L"Titel";
		if (up == L"TPE1" || up == L"ARTIST" || up == L"©ART") return L"Interpret";
		if (up == L"TPE2" || up == L"ALBUMARTIST" || up == L"ALBUM ARTIST" || up == L"AART") return L"Album-Interpret";
		if (up == L"TALB" || up == L"ALBUM" || up == L"©ALB") return L"Album";
		if (up == L"TYER" || up == L"TDRC" || up == L"DATE" || up == L"YEAR" || up == L"©DAY") return L"Jahr";
		if (up == L"TCON" || up == L"GENRE" || up == L"©GEN") return L"Genre";
		if (up == L"TRCK" || up == L"TRACKNUMBER" || up == L"TRACK" || up == L"TRKN") return L"Track-Nummer";
		if (up == L"TPOS" || up == L"DISCNUMBER" || up == L"DISC" || up == L"DISK") return L"CD / Disc";
		if (up == L"TCOM" || up == L"COMPOSER" || up == L"©WRT") return L"Komponist";
		if (up == L"TPUB" || up == L"PUBLISHER" || up == L"ORGANIZATION" || up == L"LABEL") return L"Label / Herausgeber";
		if (up == L"TCOP" || up == L"COPYRIGHT" || up == L"CPRT") return L"Copyright";
		if (up == L"TSSE" || up == L"ENCODER" || up == L"ENCODEDBY" || up == L"©TOO") return L"Encoder";
		if (up == L"COMM" || up == L"COMMENT" || up == L"DESCRIPTION" || up == L"©CMT") return L"Kommentar";
		if (up == L"TBPM" || up == L"BPM" || up == L"TMPO") return L"BPM";
		if (up == L"FILEPATH") return L"Dateipfad";
		return k;
	};

	auto addUniqueField = [&](const CString& rawName, const CString& rawVal) {
		CString val = rawVal;
		val.Trim();
		if (val.IsEmpty()) return;

		CString label = normalizeKey(rawName);
		std::wstring keyLower = label.GetString();
		for (size_t i = 0; i < keyLower.size(); ++i) {
			if (keyLower[i] >= L'A' && keyLower[i] <= L'Z') keyLower[i] += 32;
		}
		if (seenKeys.insert(keyLower).second) {
			result.push_back(std::make_pair(label, val));
		}
	};

	// 1. Standard-Tags aus der Audiodatei über ReadAudioTags
	Mp3TagInfo tags = ReadAudioTags(audioPath);
	addUniqueField(L"Titel", tags.title);
	addUniqueField(L"Interpret", tags.artist);
	addUniqueField(L"Album", tags.album);
	addUniqueField(L"Jahr", tags.year);
	addUniqueField(L"Genre", tags.genre);
	addUniqueField(L"Track-Nummer", tags.track);
	addUniqueField(L"Komponist", tags.composer);

	// 2. Alle weiteren Roh-Metadaten direkt aus dem Datei-Header (ID3v2 / FLAC / OGG / M4A)
	std::ifstream inFile(audioPath.GetString(), std::ios::binary);
	if (inFile.is_open()) {
		inFile.seekg(0, std::ios::end);
		size_t fileSize = static_cast<size_t>(inFile.tellg());
		inFile.seekg(0, std::ios::beg);

		size_t readSize = (std::min)(fileSize, static_cast<size_t>(2 * 1024 * 1024));
		if (readSize >= 12) {
			std::vector<unsigned char> data(readSize);
			inFile.read(reinterpret_cast<char*>(data.data()), readSize);

			// A) MP3 ID3v2 Frames
			if (IsMp3File(audioPath) && data[0] == 'I' && data[1] == 'D' && data[2] == '3') {
				unsigned char verMajor = data[3];
				size_t tagSize = ((data[6] & 0x7F) << 21) | ((data[7] & 0x7F) << 14) | ((data[8] & 0x7F) << 7) | (data[9] & 0x7F);
				size_t endPos = (std::min)(data.size(), 10 + tagSize);
				size_t pos = 10;

				while (pos + 10 <= endPos && data[pos] != 0) {
					std::string fid(reinterpret_cast<char*>(&data[pos]), 4);
					size_t fsize = (verMajor == 4)
						? (((data[pos + 4] & 0x7F) << 21) | ((data[pos + 5] & 0x7F) << 14) | ((data[pos + 6] & 0x7F) << 7) | (data[pos + 7] & 0x7F))
						: ((static_cast<size_t>(data[pos + 4]) << 24) | (static_cast<size_t>(data[pos + 5]) << 16) | (static_cast<size_t>(data[pos + 6]) << 8) | static_cast<size_t>(data[pos + 7]));
					if (fsize == 0 || pos + 10 + fsize > endPos) break;

					if (fid[0] == 'T' && fid != "TXXX" && fsize > 1) {
						const unsigned char* p = &data[pos + 10];
						CString textVal;
						if (p[0] == 1 || p[0] == 2) {
							size_t start = 1;
							bool be = (p[0] == 2);
							if (fsize >= 3 && p[1] == 0xFF && p[2] == 0xFE) { be = false; start = 3; }
							else if (fsize >= 3 && p[1] == 0xFE && p[2] == 0xFF) { be = true; start = 3; }
							std::wstring ws;
							for (size_t k = start; k + 1 < fsize; k += 2) {
								wchar_t ch = be ? static_cast<wchar_t>((p[k] << 8) | p[k + 1]) : static_cast<wchar_t>(p[k] | (p[k + 1] << 8));
								if (ch != 0) ws.push_back(ch);
							}
							textVal = ws.c_str();
						}
						else {
							std::string raw(reinterpret_cast<const char*>(&p[1]), fsize - 1);
							textVal = (p[0] == 3) ? FromUtf8(raw.c_str()) : CString(raw.c_str());
						}
						addUniqueField(CString(fid.c_str()), textVal);
					}
					pos += 10 + fsize;
				}
			}
			// B) FLAC Vorbis-Comments
			else if (IsFlacFile(audioPath) && strncmp(reinterpret_cast<char*>(data.data()), "fLaC", 4) == 0) {
				size_t pos = 4;
				bool isLast = false;
				while (!isLast && pos + 4 <= data.size()) {
					isLast = (data[pos] & 0x80) != 0;
					unsigned char bType = data[pos] & 0x7F;
					uint32_t bSize = (static_cast<uint32_t>(data[pos + 1]) << 16) | (static_cast<uint32_t>(data[pos + 2]) << 8) | static_cast<uint32_t>(data[pos + 3]);
					pos += 4;
					if (pos + bSize > data.size()) break;

					if (bType == 4 && bSize >= 8) {
						size_t cPos = pos;
						uint32_t vLen = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
						cPos += 4 + vLen;
						if (cPos + 4 <= pos + bSize) {
							uint32_t count = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
							cPos += 4;
							for (uint32_t i = 0; i < count && cPos + 4 <= pos + bSize; ++i) {
								uint32_t len = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
								cPos += 4;
								if (cPos + len > pos + bSize) break;
								std::string entry(reinterpret_cast<char*>(&data[cPos]), len);
								cPos += len;

								size_t eq = entry.find('=');
								if (eq != std::string::npos) {
									std::string k = entry.substr(0, eq);
									std::string kUp = k;
									for (size_t c = 0; c < kUp.size(); ++c) if (kUp[c] >= 'a' && kUp[c] <= 'z') kUp[c] -= 32;
									if (kUp != "LYRICS" && kUp != "UNSYNCEDLYRICS" && kUp != "SYNCEDLYRICS") {
										addUniqueField(FromUtf8(k.c_str()), FromUtf8(entry.substr(eq + 1).c_str()));
									}
								}
							}
						}
						break;
					}
					pos += bSize;
				}
			}
			// C) OGG Vorbis-Comments
			else if (IsOggFile(audioPath)) {
				const char* marker = "\x03vorbis";
				auto it = std::search(data.begin(), data.end(), marker, marker + 7);
				if (it != data.end()) {
					size_t cPos = std::distance(data.begin(), it) + 7;
					if (cPos + 4 <= data.size()) {
						uint32_t vLen = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
						cPos += 4 + vLen;
						if (cPos + 4 <= data.size()) {
							uint32_t count = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
							cPos += 4;
							for (uint32_t i = 0; i < count && cPos + 4 <= data.size(); ++i) {
								uint32_t len = data[cPos] | (data[cPos + 1] << 8) | (data[cPos + 2] << 16) | (data[cPos + 3] << 24);
								cPos += 4;
								if (cPos + len > data.size()) break;
								std::string entry(reinterpret_cast<char*>(&data[cPos]), len);
								cPos += len;
								size_t eq = entry.find('=');
								if (eq != std::string::npos) {
									addUniqueField(FromUtf8(entry.substr(0, eq).c_str()), FromUtf8(entry.substr(eq + 1).c_str()));
								}
							}
						}
					}
				}
			}
			// D) M4A / MP4 Atoms
			else if (IsM4aFile(audioPath)) {
				const char* atoms[] = { "\xA9" "nam", "\xA9" "ART", "aART", "\xA9" "alb", "\xA9" "day", "\xA9" "gen", "\xA9" "wrt", "\xA9" "too", "\xA9" "cmt", "cprt" };
				for (size_t a = 0; a < _countof(atoms); ++a) {
					for (size_t i = 0; i + 24 < data.size(); ++i) {
						if (memcmp(&data[i + 4], atoms[a], 4) == 0) {
							uint32_t atomSz = (static_cast<uint32_t>(data[i]) << 24) | (static_cast<uint32_t>(data[i + 1]) << 16) |
								(static_cast<uint32_t>(data[i + 2]) << 8) | static_cast<uint32_t>(data[i + 3]);
							if (atomSz > 24 && i + atomSz <= data.size() && memcmp(&data[i + 12], "data", 4) == 0) {
								std::string utf8(reinterpret_cast<char*>(&data[i + 24]), atomSz - 24);
								CString atomKey;
								atomKey.Format(L"%c%c%c%c", (unsigned char)atoms[a][0], atoms[a][1], atoms[a][2], atoms[a][3]);
								addUniqueField(atomKey, FromUtf8(utf8.c_str()));
								break;
							}
						}
					}
				}
			}
		}
		inFile.close();
	}

	// 3. Alle Spalten aus der SQLite-Datenbank (Tracks) für diesen Song ergänzen (nur was noch fehlt!)
	sqlite3* db = nullptr;
	if (sqlite3_open(m_dbPathUtf8.c_str(), &db) == SQLITE_OK) {
		sqlite3_stmt* stmt = nullptr;
		if (sqlite3_prepare_v2(db, "SELECT * FROM Tracks WHERE FilePath = ? COLLATE NOCASE;", -1, &stmt, NULL) == SQLITE_OK) {
			std::string uPath = ToUtf8(audioPath);
			sqlite3_bind_text(stmt, 1, uPath.c_str(), -1, SQLITE_TRANSIENT);

			if (sqlite3_step(stmt) == SQLITE_ROW) {
				int colCount = sqlite3_column_count(stmt);
				for (int c = 0; c < colCount; ++c) {
					const char* colName = sqlite3_column_name(stmt, c);
					const unsigned char* colText = sqlite3_column_text(stmt, c);
					if (colName && colText) {
						addUniqueField(FromUtf8(colName), FromUtf8(reinterpret_cast<const char*>(colText)));
					}
				}
			}
			sqlite3_finalize(stmt);
		}
		sqlite3_close(db);
	}

	// 4. Dateigröße ergänzen
	std::error_code ec;
	if (fs::exists(audioPath.GetString(), ec)) {
		uintmax_t bytes = fs::file_size(audioPath.GetString(), ec);
		CString sizeStr;
		sizeStr.Format(L"%.2f MB (%llu Bytes)", bytes / (1024.0 * 1024.0), (unsigned long long)bytes);
		addUniqueField(L"Dateigröße", sizeStr);
	}
	return result;
}






void CLyricsPlayerDlg::OnBnClickedBtnInfo() {
	CString targetPath = m_currentMp3Path;
	if (targetPath.IsEmpty()) {
		HTREEITEM hSel = m_treeMusic.GetSelectedItem();
		if (hSel != NULL) {
			CString* pPath = reinterpret_cast<CString*>(m_treeMusic.GetItemData(hSel));
			if (pPath != nullptr) targetPath = *pPath;
		}
	}
	if (targetPath.IsEmpty()) {
		AfxMessageBox(L"Bitte zuerst einen Titel auswählen.", MB_ICONINFORMATION);
		return;
	}
	auto fields = CollectAllTrackInfoFields(targetPath);
	if (fields.empty()) {
		AfxMessageBox(L"Keine Informationen zu dieser Datei gefunden.", MB_ICONINFORMATION);
		return;
	}
	CTrackInfoDlg infoDlg(fields);
	infoDlg.ShowModalCentered(this);
}


