#pragma once
#pragma once


// Zentrale Farbdefinitionen für das UI-Design
/*	orange
constexpr COLORREF COLOR_BG_MAIN = RGB(255, 225, 0);   // Dialog-Hintergrund (bisher Gelb)
constexpr COLORREF COLOR_GROUP_ORANGE = RGB(230, 115, 0);   // GroupBoxen & Cover-Rahmen (bisher Orange)
constexpr COLORREF COLOR_PARCHMENT = RGB(245, 236, 206); // Edit-Felder, TreeView & Listen (bisher Pergament)
constexpr COLORREF COLOR_TEXT_DARK = RGB(30, 20, 10);    // Dunkle Schrift auf Pergament/Hintergrund
constexpr COLORREF COLOR_TEXT_LIGHT = RGB(255, 255, 255); // Helle Schrift auf GroupBoxen
constexpr COLORREF COLOR_SPLITTER = RGB(80, 80, 80);    // Vertikale Trennleiste
*/
constexpr COLORREF COLOR_BG_MAIN = RGB(0, 0, 0);   // Dialog-Hintergrund (bisher Gelb)
constexpr COLORREF COLOR_GROUP_ORANGE = RGB(0, 0, 0);   // GroupBoxen & Cover-Rahmen (bisher Orange)
constexpr COLORREF COLOR_PARCHMENT = RGB(250, 244, 228); // Edit-Felder, TreeView & Listen (bisher Pergament)
constexpr COLORREF COLOR_TEXT_DARK = RGB(0, 255, 0);    // Dunkle Schrift auf Pergament/Hintergrund
constexpr COLORREF COLOR_TEXT_LIGHT = RGB(0, 255, 0); // Helle Schrift auf GroupBoxen
constexpr COLORREF COLOR_SPLITTER = RGB(80, 80, 80);    // Vertikale Trennleiste
constexpr COLORREF COLOR_TREEVIEW = RGB(250, 244, 228);    // Treeview
constexpr COLORREF COLOR_TEXT_TIME = RGB(0, 0, 0);       // Schwarze Schrift für Zeitanzeige (IDC_EDIT_TIME)
/*
constexpr COLORREF COLOR_WAVE_BG = RGB(35, 25, 18);    // Dunkler Hintergrund für das Live-Band
constexpr COLORREF COLOR_WAVE_PLAYED = RGB(255, 165, 0);   // Bereits gespielte Balken (links der Mitte)
constexpr COLORREF COLOR_WAVE_UPCOMING = RGB(130, 105, 80);  // Kommende Balken (rechts der Mitte)
constexpr COLORREF COLOR_WAVE_CURSOR = RGB(255, 60, 60);   // Zentrale Playhead-Linie in der Mitte
*/

constexpr COLORREF COLOR_WAVE_BG = RGB(0, 0, 0);    // Dunkler Hintergrund für das Live-Band
constexpr COLORREF COLOR_WAVE_PLAYED = RGB(200, 0, 0);   // Bereits gespielte Balken (links der Mitte)
constexpr COLORREF COLOR_WAVE_UPCOMING = RGB(255, 0, 0);  // Kommende Balken (rechts der Mitte)
constexpr COLORREF COLOR_WAVE_CURSOR = RGB(0, 255, 0);   // Zentrale Playhead-Linie in der Mitte

constexpr COLORREF COLOR_SPLITTER_LIGHT = RGB(200, 200, 200); // Hellgrau (äußere 3D-Kanten)
constexpr COLORREF COLOR_SPLITTER_DARK = RGB(80, 80, 80);    // Dunkelgrau (innere 3D-Nut)

///constexpr COLORREF COLOR_DODECA_BG = RGB(35, 25, 18);    // Dunkler Hintergrund
//constexpr COLORREF COLOR_DODECA_WIRE = RGB(255, 190, 0);   // Gold-Orange für die Drahtgitter-Kanten
constexpr COLORREF COLOR_DODECA_BG = RGB(0,0,0);    // Dunkler Hintergrund
constexpr COLORREF COLOR_DODECA_WIRE = RGB(0, 250, 0);   // Gold-Orange für die Drahtgitter-Kanten

constexpr COLORREF COLOR_MARQUEE_BG = COLOR_BG_MAIN;      // Hintergrund (übernimmt Haupt-Hintergrundfarbe oder eigene RGB-Farbe)
constexpr COLORREF COLOR_MARQUEE_TEXT = RGB(220, 0, 0);     // Fette rote Schrift


struct IMFMediaSession;
struct IMFMediaSource;
struct IMFTopology;


#include "afxcmn.h"
#include "afxwin.h"
#include "ScanProgressDlg.h"
#include "LyricsListBox.h"

#define WM_USER_SCAN_INIT     (WM_USER + 100) // wParam = totalFiles, lParam = 0 (Scan) oder 1 (Load)
#define WM_USER_SCAN_TRACK    (WM_USER + 101) // lParam = TrackTransferData*
#define WM_USER_SCAN_FINISHED (WM_USER + 102) // Abschluss
#define WM_USER_SCAN_PROGRESS (WM_USER + 103) // wParam = current, lParam = total
// Über class CLyricsPlayerDlg definieren:
#define ID_MENU_DELETE_COVER 32771
#define ID_MENU_LOAD_COVER   32772
#define ID_MENU_EMBED        32773
#define ID_MENU_LOAD_LYRICS  32774
#define ID_MENU_CREATE_M3U   32775
#define ID_MENU_CREATE_PDF 32776
#define ID_MENU_DELETE_SONG  32777


struct TrackTransferData {
	CString artist;
	CString album;
	CString title;
	CString filePath;
	HBITMAP hCoverBmp; // Im Hintergrund-Thread fertig skaliertes 64x64 Cover (oder NULL)
	int currentIndex;
	int totalCount;

	TrackTransferData() : hCoverBmp(NULL), currentIndex(0), totalCount(0) {}
};

struct TrackBatchData {
	std::vector<TrackTransferData> tracks;
};




struct LrcLine {
	long timeMs;
	CString text;
};


// Über class CLyricsPlayerDlg definieren:
struct Mp3TagInfo {
	CString title;
	CString artist;
	CString album;
	CString year;
	CString genre;
	CString track;
	CString composer;
	CString lyrics; // Neu: Eingebettete Lyrics (USLT)
	std::vector<unsigned char> coverData; // Neu: Eingebettete Bilddaten (APIC)
};




class CPdfFontDlg : public CDialogEx {
public:
	int m_selectedFontSize;
	CPdfFontDlg(CWnd* pParent = nullptr) : CDialogEx(IDD_PDF_FONT_DIALOG, pParent), m_selectedFontSize(12) {}

protected:
	CComboBox m_comboSize;

	virtual void DoDataExchange(CDataExchange* pDX) override {
		CDialogEx::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_COMBO_FONTSIZE, m_comboSize);
	}

	virtual BOOL OnInitDialog() override {
		CDialogEx::OnInitDialog();
		int sizes[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 24 };
		for (int i = 0; i < 10; ++i) {
			CString s;
			s.Format(L"%d", sizes[i]);
			int idx = m_comboSize.AddString(s);
			if (sizes[i] == m_selectedFontSize) {
				m_comboSize.SetCurSel(idx);
			}
		}
		return TRUE;
	}

	virtual void OnOK() override {
		CString text;
		m_comboSize.GetWindowText(text);
		int val = _wtoi(text);
		if (val >= 6 && val <= 72) {
			m_selectedFontSize = val;
		}
		CDialogEx::OnOK();
	}
};





class CWatermarkListBox : public CListBox {
public:
	Gdiplus::Bitmap* m_pWatermarkBmp;
	COLORREF m_bgColor;
	COLORREF m_textColor;

	CWatermarkListBox() : m_pWatermarkBmp(nullptr), m_bgColor(RGB(245, 236, 206)), m_textColor(RGB(0, 0, 0)) {}
	~CWatermarkListBox() {
		if (m_pWatermarkBmp != nullptr) {
			delete m_pWatermarkBmp;
			m_pWatermarkBmp = nullptr;
		}
	}

	void SetWatermark(UINT nIDResource, COLORREF bgColor, COLORREF textColor) {
		m_bgColor = bgColor;
		m_textColor = textColor;

		if (m_pWatermarkBmp != nullptr) {
			delete m_pWatermarkBmp;
			m_pWatermarkBmp = nullptr;
		}

		HBITMAP hDib = static_cast<HBITMAP>(LoadImage(
			AfxGetResourceHandle(),
			MAKEINTRESOURCE(nIDResource),
			IMAGE_BITMAP,
			0, 0,
			LR_CREATEDIBSECTION | LR_DEFAULTSIZE
			));

		if (hDib != NULL) {
#ifdef _DEBUG
#undef new
#endif
			m_pWatermarkBmp = Gdiplus::Bitmap::FromHBITMAP(hDib, NULL);
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
			DeleteObject(hDib);
		}
		if (GetSafeHwnd() != NULL) {
			Invalidate(TRUE);
		}

	}



	void DrawBackgroundWithWatermark(CDC& targetDC, const CRect& clientRect, const CRect& drawArea) {
		targetDC.FillSolidRect(&drawArea, m_bgColor);

		if (m_pWatermarkBmp == nullptr || m_pWatermarkBmp->GetLastStatus() != Gdiplus::Ok) return;

		int bmW = static_cast<int>(m_pWatermarkBmp->GetWidth());
		int bmH = static_cast<int>(m_pWatermarkBmp->GetHeight());
		if (bmW <= 0 || bmH <= 0) return;

		int maxW = static_cast<int>(clientRect.Width()) - 40;
		int maxH = static_cast<int>(clientRect.Height()) - 40;
		if (maxW <= 10 || maxH <= 10) return;

		int destW = (std::min)(maxW, bmW);
		int destH = destW * bmH / bmW;
		if (destH > maxH) {
			destH = maxH;
			destW = destH * bmW / bmH;
		}

		int x = (clientRect.Width() - destW) / 2;
		int y = (clientRect.Height() - destH) / 2;

		// Clipping auf den aktuellen Zeichenbereich (damit jede Zeile nur ihren Ausschnitt zeichnet)
		Gdiplus::Graphics graphics(targetDC.GetSafeHdc());
		graphics.SetClip(Gdiplus::Rect(drawArea.left, drawArea.top, drawArea.Width(), drawArea.Height()));

		// Halbtransparente Matrix (Alpha = 0.22f -> 22 % Deckkraft)
		Gdiplus::ColorMatrix colorMatrix = {
			1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 0.0f, 0.22f, 0.0f,
			0.0f, 0.0f, 0.0f, 0.0f, 1.0f
		};
		Gdiplus::ImageAttributes imgAttr;
		imgAttr.SetColorMatrix(&colorMatrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);

		graphics.DrawImage(m_pWatermarkBmp,
			Gdiplus::Rect(x, y, destW, destH),
			0, 0, bmW, bmH,
			Gdiplus::UnitPixel, &imgAttr);
	}

	virtual void MeasureItem(LPMEASUREITEMSTRUCT lpMIS) override {
		lpMIS->itemHeight = 22;
	}

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDIS) override {
		if (lpDIS->itemID == (UINT)-1) return;

		CDC dc;
		dc.Attach(lpDIS->hDC);

		CRect clientRect;
		GetClientRect(&clientRect);
		CRect itemRect = lpDIS->rcItem;

		// 1. Hintergrund + halbtransparentes GDI+ Wasserzeichen
		DrawBackgroundWithWatermark(dc, clientRect, itemRect);

		// 2. Aktive Zeile hervorheben
		bool isSelected = (lpDIS->itemState & ODS_SELECTED) != 0;
		if (isSelected) {
			dc.FillSolidRect(&itemRect, RGB(230, 115, 0));
			dc.SetTextColor(RGB(255, 255, 255));
		}
		else {
			dc.SetTextColor(m_textColor);
		}

		// 3. Dialog-Font setzen & Text sauber zeichnen
		CFont* pFont = GetFont();
		CFont* pOldFont = pFont ? dc.SelectObject(pFont) : nullptr;

		CString text;
		GetText(lpDIS->itemID, text);

		dc.SetBkMode(TRANSPARENT);
		CRect textRect = itemRect;
		textRect.left += 8;
		dc.DrawText(text, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

		if (pOldFont) dc.SelectObject(pOldFont);
		dc.Detach();
	}

protected:
	afx_msg BOOL OnEraseBkgnd(CDC* pDC) {
		CRect clientRect;
		GetClientRect(&clientRect);
		DrawBackgroundWithWatermark(*pDC, clientRect, clientRect);
		return TRUE;
	}
	afx_msg void OnPaint() {
		if (GetCount() == 0) {
			CPaintDC dc(this);
			CRect clientRect;
			GetClientRect(&clientRect);
			DrawBackgroundWithWatermark(dc, clientRect, clientRect);
			return;
		}
		Default();
	}


	DECLARE_MESSAGE_MAP()
};




class CLyricsPlayerDlg : public CDialogEx {
public:
	CLyricsPlayerDlg(CWnd* pParent = NULL);

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_LYRICSPLAYER_DIALOG };
#endif








protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg void OnDestroy();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnTvnSelchangedTreeMusic(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnBnClickedBtnScan();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	// In CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnBnClickedBtnPlay();
	afx_msg void OnBnClickedBtnPause();
	afx_msg void OnBnClickedBtnStop();
	// In CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	// In CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnEnChangeEditSearch();
	// In class CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	// In CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	// Unter protected: ergänzen:
	afx_msg LRESULT OnScanInit(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnScanTrack(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnScanFinished(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnScanProgress(WPARAM wParam, LPARAM lParam);
	// In class CLyricsPlayerDlg unter protected: ergänzen:
	//afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnNMRclickTreeMusic(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnDeleteCover();
	// In class CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnLoadCover();
	// In class CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnBnClickedBtnUpdateLib();
	// In class CLyricsPlayerDlg unter protected: ergänzen:
	afx_msg void OnEmbedMedia();
	afx_msg void OnLoadLyrics();
	afx_msg void OnBnClickedBtnSaveId3();
	afx_msg void OnCreateM3u();
	afx_msg void OnBnClickedBtnClearDb();
	afx_msg void OnCreatePdf();
	afx_msg void OnDeleteSong();
	DECLARE_MESSAGE_MAP()

private:
	CButton m_chkItunes;
	CButton m_chkMusicBrainz;
	CButton m_chkDeezer;
	CButton m_chkLrcGet;

	CString m_liveLastArtist;
	CString m_liveLastAlbum;
	CString m_liveLastTitle; // <-- Diese Zeile ergänzen

	CBitmap m_bmpNoteDefault;
	CEdit m_editVolume;
	CWatermarkListBox m_listLyrics;

	CStatic m_picDodeca;
	double  m_dodecaAngleX;
	double  m_dodecaAngleY;
	double  m_dodecaAngleZ;

	void DrawRotatingDodecahedron(CDC& dc, const CRect& rect);
	CStatic m_picMarquee;
	CFont   m_fontMarquee;
	int     m_marqueeOffsetX;
	CString m_marqueeText;

	void DrawScrollingMarquee(CDC& dc, const CRect& rect);


	CStatic m_picWaveform;
	std::vector<float> m_waveformPeaks;     // 20 Peaks pro Sekunde (alle 50 ms ein Wert 0.0..1.0)
	CCriticalSection m_csWaveform;
	long m_waveCurrentPosMs;
	volatile long m_waveGenerationId;

	void StartWaveformExtraction(const CString& audioPath);
	static UINT AFX_CDECL ExtractWaveformThreadProc(LPVOID pParam);
	void DrawScrollingWaveform(CDC& dc, const CRect& rect);


	bool WriteLyricsToPdfFile(const CString& pdfPath, const CString& headerTitle, const std::vector<CString>& lines, int fontSizePt);
	bool WriteAudioTagsToFile(const CString& filePath, const Mp3TagInfo& newTags);
	bool UpdateNonEmptyAudioTagsInFile(const CString& filePath, const Mp3TagInfo& partialTags);

	bool WriteFlacTagsToFile(const CString& flacPath, const Mp3TagInfo& tags, bool onlyNonEmpty);
	bool WriteM4aTagsToFile(const CString& m4aPath, const Mp3TagInfo& tags, bool onlyNonEmpty);

	void RefreshArtistBranchInTree(const CString& artistName, const CString& selectAlbum = L"", const CString& selectTrackPath = L"");

							 // In class CLyricsPlayerDlg unter private:
	IMFMediaSession* m_pMediaSession;
	IMFMediaSource*  m_pMediaSource;
	bool             m_bMfInitialized;

	void CleanupMediaFoundation();
	HRESULT CreatePlaybackTopology(IMFMediaSource* pSource, IMFTopology** ppTopology);

	void ClearId3Edits();
	bool UpdateNonEmptyId3TagsInMp3(const CString& mp3Path, const Mp3TagInfo& partialTags);


	CEdit m_editStats;
	void UpdateLibraryStats();

	// In class CLyricsPlayerDlg unter private: ergänzen:
	CToolTipCtrl m_toolTip;
	CMFCButton  m_btnSaveId3;
	HICON m_hIconSave;
	/*
	IGraphBuilder*  m_pGraphBuilder;
	IMediaControl*  m_pMediaControl;
	IMediaSeeking*  m_pMediaSeeking;
	IBasicAudio*    m_pBasicAudio;
	IMediaEvent*    m_pMediaEvent;
	*/
//	void CleanupDirectShow();

//	IMFMediaSession* m_pMediaSession;
//	IMFMediaSource*  m_pMediaSource;
//	bool             m_bMfInitialized;

//	void CleanupMediaFoundation();
//	HRESULT CreatePlaybackTopology(IMFMediaSource* pSource, IMFTopology** ppTopology);



	static bool IsOggFile(const CString& filePath);
	static bool IsM4aFile(const CString& filePath);
	static Mp3TagInfo ReadOggTags(const CString& oggPath);
	static Mp3TagInfo ReadM4aTags(const CString& m4aPath);


	// In class CLyricsPlayerDlg unter private: ergänzen:
	static bool IsFlacFile(const CString& filePath);
	static bool IsMp3File(const CString& filePath);
	static Mp3TagInfo ReadAudioTags(const CString& filePath);
	static Mp3TagInfo ReadId3Tags(const CString& mp3Path);
	static Mp3TagInfo ReadFlacTags(const CString& flacPath);


	bool WriteId3TagsToMp3(const CString& mp3Path, const Mp3TagInfo& newTags);
	// In class CLyricsPlayerDlg unter private: ergänzen:
	bool EmbedCoverAndLyricsIntoMp3(const CString& mp3Path, const std::vector<unsigned char>& jpegBytes, const CString& lyricsText);
	// In class CLyricsPlayerDlg unter private: ergänzen:
	bool EmbedLyricsIntoSingleMp3(const CString& mp3Path, const CString& lyricsText);
	static UINT AFX_CDECL UpdateLibraryThreadProc(LPVOID pParam);

	// In class CLyricsPlayerDlg unter private: ergänzen:
	bool SaveAsRealJpegAndFolderJpg(const std::string& rawImageData, const CString& albumFolderPath);
	int GetEncoderClsid(const WCHAR* format, CLSID* pClsid);
	void EmbedCoverInAlbumMp3s(const CString& albumFolderPath, const CString& jpegFilePath);
	bool EmbedApicIntoSingleMp3(const CString& mp3Path, const std::vector<unsigned char>& jpegBytes);

	std::string HttpGetFromHost(const CString& host, const CString& path, bool useHttps = true);
	CString CleanSearchTerm(const CString& input);
	// In class CLyricsPlayerDlg unter private: ergänzen:
	bool ResolveAlbumFromContext(CString& outAlbumFolder, CString& outArtist, CString& outAlbum, CString& outSampleMp3, HTREEITEM& outAlbumNode);
	bool TryDownloadFromLrcLibCover(const CString& artist, const CString& album, const CString& targetJpgPath);
	// In class CLyricsPlayerDlg unter private: ergänzen:
	HTREEITEM m_hContextTreeItem; // Merkt das per Rechtsklick gewählte Baum-Element
	void DeleteCoverForAlbumFolder(const CString& albumFolderPath, HTREEITEM hAlbumNode);

	bool DownloadCoverArt(const CString& albumFolderPath, const CString& artist, const CString& album);
	bool TryDownloadFromItunes(const CString& artist, const CString& album, const CString& targetJpgPath);
	bool TryDownloadFromMusicBrainz(const CString& artist, const CString& album, const CString& targetJpgPath);
	bool TryDownloadFromDeezer(const CString& artist, const CString& album, const CString& targetJpgPath);

	std::string HttpGetString(const CString& url);
	bool HttpDownloadToFile(const CString& url, const CString& targetFilePath);


	bool DownloadLyricsFromLrcLib(const CString& mp3Path, const Mp3TagInfo& tags, long durationSec);
	std::string UrlEncodeUtf8(const CString& text);
	CString ExtractJsonStringField(const std::string& json, const std::string& fieldName);

		// In class CLyricsPlayerDlg unter private: ergänzen:
	Gdiplus::Bitmap* m_pEmbeddedCover; // Aktuell angezeigtes eingebettetes Cover im Player

	static std::vector<unsigned char> DecodeId3ApicFrame(const std::vector<unsigned char>& data);
	static Gdiplus::Bitmap* CreateBitmapFromMemory(const std::vector<unsigned char>& imageData);
	void LoadCoverForTrack(const CString& mp3Path);

	// In class CLyricsPlayerDlg unter private: ergänzen:
	static CString DecodeId3UsltFrame(const std::vector<unsigned char>& data);
	CEvent m_eventBatchDone;
	static HBITMAP CreateScaledCoverBitmap(const CString& albumFolderPath);
	bool m_isScanning;

	// Unter private: ergänzen:
	CScanProgressDlg* m_pScanDlg;
	CWinThread* m_pWorkerThread;
	volatile bool m_bCancelThread;

	// Zustand für das Live-Befüllen im UI-Thread
//	CString m_liveLastArtist;
//	CString m_liveLastAlbum;
	HTREEITEM m_hLiveArtist;
	HTREEITEM m_hLiveAlbum;

	void PrepareTreeForLiveLoad();
	static UINT AFX_CDECL ScanAndLoadThreadProc(LPVOID pParam);
	static UINT AFX_CDECL LoadOnlyThreadProc(LPVOID pParam);


	// In class CLyricsPlayerDlg unter private: ergänzen:
	HTREEITEM m_hPlayingItem;

	// In CLyricsPlayerDlg unter private: ergänzen (m_progressScan entfernen):
	CSliderCtrl m_sliderPos;
	CSliderCtrl m_sliderVol;
	int m_volume;          // 0 bis 1000 für MCI
	bool m_isDraggingPos;  // Verhindert Springen, während der Nutzer den Slider zieht

	void SaveSettings();
	void LoadSettings();
	void ApplyVolume();

	// In class CLyricsPlayerDlg unter private: ergänzen:
	CEdit m_editTitle;
	CEdit m_editArtist;
	CEdit m_editAlbum;
	CEdit m_editYear;
	CEdit m_editGenre;
	CEdit m_editTrack;
	CEdit m_editComposer;

	void LoadMp3Tags(const CString& mp3Path);
//	static Mp3TagInfo ReadId3Tags(const CString& mp3Path);
	static CString DecodeId3TextFrame(const std::vector<unsigned char>& data);
	void DrawSplitterTrackLine(int x);

	CBrush m_orangeBrush;
	CTreeCtrl m_treeMusic;
	HTREEITEM m_hLastSearchMatch;
	CStatic m_picCover;
	//CLyricsListBox m_listLyrics;
	//CProgressCtrl m_progressScan;
	CImageList m_imageList;

	std::vector<LrcLine> m_lyrics;
	CString m_currentCoverPath;
	std::string m_dbPathUtf8;
	ULONG_PTR m_gdiplusToken;

	// In CLyricsPlayerDlg unter private: ergänzen:
	CEdit m_editSearch;
	HICON m_hIconApp;
	bool m_isSearching;

	HTREEITEM FindBestTreeMatch(HTREEITEM hItem, const CString& searchLower, HTREEITEM& bestContainsMatch);

	CBrush m_parchmentBrush;
	// In CLyricsPlayerDlg unter private: ergänzen:
	HICON m_hIconQuest;
	CBrush m_blackBrush;
	// In CLyricsPlayerDlg unter private: ergänzen:
	CButton m_btnPlay;
	CButton m_btnPause;
	CButton m_btnStop;
	CEdit m_editTime;

	HICON m_hIconPlay;
	HICON m_hIconPause;
	HICON m_hIconStop;

	CString m_currentMp3Path;
	long m_totalLengthMs;
	bool m_isPaused;

	// In class CLyricsPlayerDlg unter private: ergänzen:
	int m_splitterX;          // Aktuelle X-Position des Trennbalkens
	bool m_isDraggingSplitter;
	CRect m_splitterRect;     // Rechteck der Trennleiste zum Anklicken & Zeichnen
	std::map<UINT, CRect> m_initialRightRects; // Ursprungs-Geometrie der rechten Controls

	void UpdateLayout();

	CString FormatTimeMs(long ms);
	void InitDatabase();
	void ScanDirectoryToDatabase(const CString& rootPath);
	void LoadTreeFromDatabase();
	int AddAlbumCoverToImageList(const CString& albumFolderPath);
	void PlayMp3(const CString& filePath);
	void LoadLrcFile(const CString& mp3Path);
	void DisplayCover(const CString& folderPath);
	void FreeTreeData(HTREEITEM hItem);

	static std::string ToUtf8(const CString& wideStr);
	static CString FromUtf8(const char* utf8Str);
};
