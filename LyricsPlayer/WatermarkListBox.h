#pragma once


class CWatermarkListBox : public CListBox {
public:
	Gdiplus::Bitmap* m_pWatermarkBmp;
	COLORREF m_bgColor;
	COLORREF m_textColor;
	CFont m_fontNormal;
	CFont m_fontBold;
	int m_itemHeight;
	float m_watermarkAlpha;

	CWatermarkListBox()
		: m_pWatermarkBmp(nullptr), m_bgColor(RGB(245, 236, 206)),
		m_textColor(RGB(0, 0, 0)), m_itemHeight(22), m_watermarkAlpha(0.05f) {}

	~CWatermarkListBox() {
		if (m_pWatermarkBmp != nullptr) {
			delete m_pWatermarkBmp;
			m_pWatermarkBmp = nullptr;
		}
	}

	void SetWatermarkAlpha(float alpha) {
		if (alpha < 0.0f) alpha = 0.0f;
		if (alpha > 1.0f) alpha = 1.0f;
		m_watermarkAlpha = alpha;
		if (GetSafeHwnd() != NULL) {
			Invalidate(FALSE);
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

		if (!m_fontBold.GetSafeHandle() && GetSafeHwnd() != NULL) {
			CFont* pBaseFont = GetFont();
			if (pBaseFont != nullptr) {
				LOGFONT lf = { 0 };
				pBaseFont->GetLogFont(&lf);
				lf.lfWeight = FW_BOLD;
				m_fontBold.CreateFontIndirect(&lf);
			}
		}

		if (GetSafeHwnd() != NULL) {
			Invalidate(TRUE);
		}
	}

	void SetLyricsFont(const CString& fontName, int ptSize, bool isBold, bool isItalic) {
		if (m_fontNormal.GetSafeHandle()) m_fontNormal.DeleteObject();
		if (m_fontBold.GetSafeHandle())   m_fontBold.DeleteObject();

		CDC* pDC = GetSafeHwnd() ? GetDC() : nullptr;
		int logPixelsY = pDC ? pDC->GetDeviceCaps(LOGPIXELSY) : 96;
		if (pDC) ReleaseDC(pDC);

		int height = -MulDiv(ptSize, logPixelsY, 72);

		LOGFONT lf = { 0 };
		lf.lfHeight = height;
		lf.lfWeight = isBold ? FW_BOLD : FW_NORMAL;
		lf.lfItalic = isItalic ? TRUE : FALSE;
		lf.lfCharSet = DEFAULT_CHARSET;
		lf.lfQuality = CLEARTYPE_QUALITY;
		wcsncpy_s(lf.lfFaceName, fontName, LF_FACESIZE - 1);

		m_fontNormal.CreateFontIndirect(&lf);

		// Aktive Zeile immer fett (bzw. extra fett, falls Bold bereits aktiviert ist)
		lf.lfWeight = isBold ? FW_HEAVY : FW_BOLD;
		m_fontBold.CreateFontIndirect(&lf);

		// Zeilenhöhe dynamisch an die gewählte Punktgröße anpassen
		m_itemHeight = (std::max)(20, static_cast<int>(ptSize * 1.85));
		if (GetSafeHwnd() != NULL) {
			SetItemHeight(0, m_itemHeight);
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

		// Halbtransparente Matrix mit dynamischem Slider-Transparenzwert
		Gdiplus::ColorMatrix colorMatrix = {
			1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 0.0f, m_watermarkAlpha, 0.0f,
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
		lpMIS->itemHeight = m_itemHeight;
	}

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDIS) override {
		if (lpDIS->itemID == (UINT)-1) return;

		CDC dc;
		dc.Attach(lpDIS->hDC);

		CRect clientRect;
		GetClientRect(&clientRect);
		CRect itemRect = lpDIS->rcItem;

		// 1. Hintergrund + halbtransparentes Buch-Wasserzeichen
		DrawBackgroundWithWatermark(dc, clientRect, itemRect);

		// 2. Aktive Zeile mit blauer, fetter Schrift hervorheben
		bool isSelected = (lpDIS->itemState & ODS_SELECTED) != 0;
		CFont* pFontToUse = isSelected
			? (m_fontBold.GetSafeHandle() ? &m_fontBold : GetFont())
			: (m_fontNormal.GetSafeHandle() ? &m_fontNormal : GetFont());
		CFont* pOldFont = pFontToUse ? dc.SelectObject(pFontToUse) : nullptr;

		dc.SetTextColor(isSelected ? COLOR_TEXT_LYRIC_ACTIVE : m_textColor);
		dc.SetBkMode(TRANSPARENT);

		CString fullText;
		GetText(lpDIS->itemID, fullText);

		// Prüfen, ob ein Zeitstempel "[mm:ss...]" am Anfang steht
		CString timeTag;
		CString lyricBody = fullText;
		if (fullText.GetLength() >= 7 && fullText[0] == L'[') {
			int closeBracket = fullText.Find(L']');
			if (closeBracket > 2 && closeBracket <= 12) {
				timeTag = fullText.Left(closeBracket + 1);
				lyricBody = fullText.Mid(closeBracket + 1);
				lyricBody.TrimLeft();
			}
		}

		// 3a. Zeitstempel linksbündig zeichnen (nur wenn vorhanden)
		if (!timeTag.IsEmpty()) {
			CRect timeRect = itemRect;
			timeRect.left += 8;
			dc.DrawText(timeTag, &timeRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		}

		// 3b. Eigentliche Lyrics-Zeile weiterhin exakt zentriert zeichnen
		CRect textRect = itemRect;
		dc.DrawText(lyricBody, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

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
