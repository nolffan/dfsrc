// TrnGenDlg.h : header file
//

#if !defined(AFX_TRNGENDLG_H__TRNGEN__INCLUDED_)
#define AFX_TRNGENDLG_H__TRNGEN__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CTrnGenDlg dialog

class CTrnGenDlg : public CDialog
{
// Construction
public:
	CTrnGenDlg(CWnd* pParent = NULL);	// standard constructor

	int LoadProject(char *filename);
	int ProcessArgs(struct ARGS *args, int line);
	void ChangeExt(CString &name, char *ext);
	void AddLog(CString &text);
	void AddLog(char *text);

// Dialog Data
	//{{AFX_DATA(CTrnGenDlg)
	enum { IDD = IDD_TRNGEN_DIALOG };
	CProgressCtrl	m_Progress4;
	CProgressCtrl	m_Progress3;
	CProgressCtrl	m_Progress2;
	CEdit	m_Status4;
	CEdit	m_Status3;
	CEdit	m_Status2;
	CEdit	m_Status1;
	CProgressCtrl	m_Progress1;
	CListBox	m_OutputList;
	CString	m_TerrainName;
	CString	m_Creator;
	CString	m_Input;
	CString	m_Output;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CTrnGenDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
public:
	HICON m_hIcon;
	CString m_Path;
	int m_bProjectLoaded;

protected:
	// Generated message map functions
	//{{AFX_MSG(CTrnGenDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnFileExit();
	afx_msg void OnFileOpenProject();
	afx_msg void OnBuildBeginBuild();
	afx_msg void OnBuildStopBuild();
	afx_msg void OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu);
	afx_msg void OnClose();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TRNGENDLG_H__TRNGEN__INCLUDED_)
