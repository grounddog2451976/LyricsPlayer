#pragma once
#include "afxcmn.h"
#include "afxwin.h"

class CScanProgressDlg : public CDialogEx {
public:
	CScanProgressDlg(CWnd* pParent = NULL);

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_SCAN_DIALOG };
#endif

	void SetTotalFiles(int total);
	void UpdateProgress(int current, int total);
	void SetStatusText(const CString& title);
	void ShowCancelButton(bool bShow);
	virtual BOOL OnInitDialog() override;
	virtual void OnCancel() override;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	afx_msg void OnClose();
	afx_msg void OnBnClickedBtnCancelScan();
	DECLARE_MESSAGE_MAP()

private:
	CProgressCtrl m_progress;
	CEdit m_editCount;

public:
	bool m_bAllowClose;

	void SetAllowClose(bool allow) {
		m_bAllowClose = allow;
		if (GetSafeHwnd()) {
			CMenu* pSysMenu = GetSystemMenu(FALSE);
			if (pSysMenu != nullptr) {
				UINT flags = allow ? (MF_BYCOMMAND | MF_ENABLED) : (MF_BYCOMMAND | MF_DISABLED | MF_GRAYED);
				pSysMenu->EnableMenuItem(SC_CLOSE, flags);
			}
		}
	}
};
