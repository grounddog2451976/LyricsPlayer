#pragma once
#include <afxwin.h>

class CLyricsListBox : public CListBox {
public:
	CLyricsListBox();
	virtual ~CLyricsListBox();

	void LoadBackgroundBitmap(UINT nIDResource);

protected:
	CBitmap m_bmpBackground;
	int m_bmpWidth;
	int m_bmpHeight;

	void DrawBookBackground(CDC* pDC, const CRect& targetRect, const CRect& fullClientRect);

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);
	virtual void MeasureItem(LPMEASUREITEMSTRUCT lpMeasureItemStruct);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	DECLARE_MESSAGE_MAP()
};
