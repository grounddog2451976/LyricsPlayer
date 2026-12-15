#include "stdafx.h"
#include "LyricsPlayer.h"
#include "ScanProgressDlg.h"
#include "LyricsPlayerDlg.h"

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
	ON_BN_CLICKED(IDC_BTN_CANCEL_SCAN, &CScanProgressDlg::OnBnClickedBtnCancelScan)
	ON_WM_CLOSE()
END_MESSAGE_MAP()

void CScanProgressDlg::ShowCancelButton(bool bShow) {
	if (CWnd* pBtn = GetDlgItem(IDC_BTN_CANCEL_SCAN)) {
		pBtn->ShowWindow(bShow ? SW_SHOW : SW_HIDE);
		pBtn->EnableWindow(bShow ? TRUE : FALSE);
	}
}

void CScanProgressDlg::OnBnClickedBtnCancelScan() {
	if (CWnd* pBtn = GetDlgItem(IDC_BTN_CANCEL_SCAN)) {
		pBtn->EnableWindow(FALSE); // Doppelklick verhindern
	}
	SetStatusText(L"Einlesen wird abgebrochen...");

	CLyricsPlayerDlg* pMainDlg = dynamic_cast<CLyricsPlayerDlg*>(GetParent());
	if (pMainDlg != nullptr) {
		pMainDlg->CancelDatabaseLoad();
	}
}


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
		if (total > 0) {
			m_progress.SetRange32(0, total);
		}
		m_progress.SetPos(current);
		m_progress.UpdateWindow();
	}
	if (m_editCount.GetSafeHwnd()) {
		CString txt;
		txt.Format(L"%d / %d Audio-Dateien", current, total);
		m_editCount.SetWindowText(txt);
		m_editCount.UpdateWindow();
	}
}


void CScanProgressDlg::SetStatusText(const CString& title) {
	if (GetSafeHwnd()) {
		SetWindowText(title);
	}
}

BOOL CScanProgressDlg::OnInitDialog() {
	CDialogEx::OnInitDialog();

	// Abbrechen-Button standardmäßig ausblenden (wird nur beim reinen DB-Einlesen aktiviert)
	ShowCancelButton(false);
	SetAllowClose(m_bAllowClose);

	// Das X-Symbol (Schließen) im Systemmenü deaktivieren
	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr) {
		pSysMenu->EnableMenuItem(SC_CLOSE, MF_BYCOMMAND | MF_DISABLED | MF_GRAYED);
	}

	return TRUE;
}



void CScanProgressDlg::OnCancel() {
	if (!m_bAllowClose) return; // Während des Scannens/Schreibens blockiert

	CLyricsPlayerDlg* pParent = dynamic_cast<CLyricsPlayerDlg*>(GetParent());
	if (pParent != nullptr) {
		pParent->m_bCancelThread = true;
	}
	ShowWindow(SW_HIDE);
}

void CScanProgressDlg::OnClose() {
	if (!m_bAllowClose) return; // Während des Scannens/Schreibens blockiert
	OnCancel();
}