#include "stdafx.h"
#include "LyricsListBox.h"

#pragma comment(lib, "msimg32.lib")

CLyricsListBox::CLyricsListBox() : m_bmpWidth(0), m_bmpHeight(0) {
}

CLyricsListBox::~CLyricsListBox() {
	if (m_bmpBackground.GetSafeHandle()) {
		m_bmpBackground.DeleteObject();
	}
}

BEGIN_MESSAGE_MAP(CLyricsListBox, CListBox)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_VSCROLL()
	ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

void CLyricsListBox::LoadBackgroundBitmap(UINT nIDResource) {
	if (m_bmpBackground.GetSafeHandle()) {
		m_bmpBackground.DeleteObject();
	}
	if (m_bmpBackground.LoadBitmap(nIDResource)) {
		BITMAP bm = { 0 };
		m_bmpBackground.GetBitmap(&bm);
		m_bmpWidth = bm.bmWidth;
		m_bmpHeight = bm.bmHeight;
	}
	if (GetSafeHwnd()) {
		Invalidate(TRUE);
		UpdateWindow();
	}
}

void CLyricsListBox::DrawBookBackground(CDC* pDC, const CRect& targetRect, const CRect& fullClientRect) {
	// 1. Hellen Pergament-Grund füllen
	pDC->FillSolidRect(&targetRect, RGB(250, 245, 230));

	if (!m_bmpBackground.GetSafeHandle() || m_bmpWidth <= 0 || m_bmpHeight <= 0) return;
	if (fullClientRect.Width() <= 0 || fullClientRect.Height() <= 0) return;

	CDC memDC;
	memDC.CreateCompatibleDC(pDC);
	CBitmap* pOldBmp = memDC.SelectObject(&m_bmpBackground);

	int srcX = (targetRect.left * m_bmpWidth) / fullClientRect.Width();
	int srcY = (targetRect.top * m_bmpHeight) / fullClientRect.Height();
	int srcW = (targetRect.Width() * m_bmpWidth) / fullClientRect.Width();
	int srcH = (targetRect.Height() * m_bmpHeight) / fullClientRect.Height();

	if (srcW > 0 && srcH > 0) {
		BLENDFUNCTION bf = { 0 };
		bf.BlendOp = AC_SRC_OVER;
		bf.BlendFlags = 0;
		bf.SourceConstantAlpha = 20; // Sehr transparentes Wasserzeichen (ca. 14% Deckkraft)
		bf.AlphaFormat = 0;

		pDC->AlphaBlend(targetRect.left, targetRect.top, targetRect.Width(), targetRect.Height(),
			&memDC, srcX, srcY, srcW, srcH, bf);
	}

	memDC.SelectObject(pOldBmp);
}

BOOL CLyricsListBox::OnEraseBkgnd(CDC* pDC) {
	CRect clientRect;
	GetClientRect(&clientRect);
	DrawBookBackground(pDC, clientRect, clientRect);
	return TRUE;
}

void CLyricsListBox::OnPaint() {
	// Wenn noch keine Lyrics geladen sind (z. B. beim Programmstart / DB-Scan),
	// zeichnen wir das Hintergrundbild selbst direkt in den CPaintDC
	if (GetCount() == 0) {
		CPaintDC dc(this);
		CRect clientRect;
		GetClientRect(&clientRect);
		DrawBookBackground(&dc, clientRect, clientRect);
		return;
	}

	// Sobald Einträge vorhanden sind, übernimmt Windows + DrawItem()
	CListBox::OnPaint();
}

void CLyricsListBox::MeasureItem(LPMEASUREITEMSTRUCT lpMeasureItemStruct) {
	lpMeasureItemStruct->itemHeight = 24;
}

void CLyricsListBox::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) {
	if (lpDrawItemStruct->itemID == (UINT)-1) return;

	CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
	CRect itemRect = lpDrawItemStruct->rcItem;
	CRect clientRect;
	GetClientRect(&clientRect);

	// 1. Passenden Ausschnitt des transparenten Buchs zeichnen
	DrawBookBackground(pDC, itemRect, clientRect);

	// 2. Songtext darüber zeichnen
	CString text;
	GetText(lpDrawItemStruct->itemID, text);

	bool isSelected = (lpDrawItemStruct->itemState & ODS_SELECTED) != 0;
	pDC->SetBkMode(TRANSPARENT);

	CFont* pOldFont = nullptr;
	CFont boldFont;

	if (isSelected) {
		LOGFONT lf = { 0 };
		GetFont()->GetLogFont(&lf);
		lf.lfWeight = FW_BOLD;
		boldFont.CreateFontIndirect(&lf);
		pOldFont = pDC->SelectObject(&boldFont);
		pDC->SetTextColor(RGB(160, 20, 0));
	}
	else {
		pDC->SetTextColor(RGB(30, 20, 10));
	}

	pDC->DrawText(text, &itemRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

	if (pOldFont) {
		pDC->SelectObject(pOldFont);
	}
}

void CLyricsListBox::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
	CListBox::OnVScroll(nSBCode, nPos, pScrollBar);
	Invalidate(FALSE);
}

BOOL CLyricsListBox::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) {
	BOOL res = CListBox::OnMouseWheel(nFlags, zDelta, pt);
	Invalidate(FALSE);
	return res;
}
