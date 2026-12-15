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

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	DECLARE_MESSAGE_MAP()

private:
	CProgressCtrl m_progress;
	CEdit m_editCount;
};
