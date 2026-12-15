#include "stdafx.h"
#include "LyricsPlayer.h"
#include "ScanProgressDlg.h"
#include "afxdialogex.h"

CScanProgressDlg::CScanProgressDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(IDD_SCAN_DIALOG, pParent) {
}

void CScanProgressDlg::DoDataExchange(CDataExchange* pDX) {
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_PROGRESS_SCAN, m_progress);
	DDX_Control(pDX, IDC_EDIT_SCAN_COUNT, m_editCount);
}

BEGIN_MESSAGE_MAP(CScanProgressDlg, CDialogEx)
END_MESSAGE_MAP()

void CScanProgressDlg::SetTotalFiles(int total) {
	if (m_progress.GetSafeHwnd()) {
		m_progress.SetRange32(0, total);
		m_progress.SetPos(0);
	}
	if (m_editCount.GetSafeHwnd()) {
		CString txt;
		txt.Format(L"0 / %d Audio-Dateien", total);
		m_editCount.SetWindowText(txt);
	}
}

void CScanProgressDlg::UpdateProgress(int current, int total) {
	if (m_progress.GetSafeHwnd()) {
		m_progress.SetPos(current);
	}
	if (m_editCount.GetSafeHwnd()) {
		CString txt;
		txt.Format(L"%d / %d Audio-Dateien", current, total);
		m_editCount.SetWindowText(txt);
	}
}

void CScanProgressDlg::SetStatusText(const CString& title) {
	if (GetSafeHwnd()) {
		SetWindowText(title);
	}
}

