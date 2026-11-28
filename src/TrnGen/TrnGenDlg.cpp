// TrnGenDlg.cpp : implementation file
//

#include "stdafx.h"
#include "TrnGen.h"
#include "TrnGenDlg.h"
#include "Build.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

int g_bStopBuild;
static CTrnGenDlg *s_pDlg;
static char s_szNull[1];

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTrnGenDlg dialog

CTrnGenDlg::CTrnGenDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CTrnGenDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CTrnGenDlg)
	m_TerrainName = _T("<No Project Loaded>");
	m_Creator = _T("<No Project Loaded>");
	m_Input = _T("<No Project Loaded>");
	m_Output = _T("<No Project Loaded>");
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_bProjectLoaded = 0;
}

void CTrnGenDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CTrnGenDlg)
	DDX_Control(pDX, IDC_PROGRESS4, m_Progress4);
	DDX_Control(pDX, IDC_PROGRESS3, m_Progress3);
	DDX_Control(pDX, IDC_PROGRESS2, m_Progress2);
	DDX_Control(pDX, IDC_STATUS4, m_Status4);
	DDX_Control(pDX, IDC_STATUS3, m_Status3);
	DDX_Control(pDX, IDC_STATUS2, m_Status2);
	DDX_Control(pDX, IDC_STATUS1, m_Status1);
	DDX_Control(pDX, IDC_PROGRESS1, m_Progress1);
	DDX_Control(pDX, IDC_OUTPUTLIST, m_OutputList);
	DDX_Text(pDX, IDC_TERRAINNAME, m_TerrainName);
	DDV_MaxChars(pDX, m_TerrainName, 63);
	DDX_Text(pDX, IDC_CREATOR, m_Creator);
	DDV_MaxChars(pDX, m_Creator, 63);
	DDX_Text(pDX, IDC_INPUT, m_Input);
	DDV_MaxChars(pDX, m_Input, 261);
	DDX_Text(pDX, IDC_OUTPUT, m_Output);
	DDV_MaxChars(pDX, m_Output, 261);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CTrnGenDlg, CDialog)
	//{{AFX_MSG_MAP(CTrnGenDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_COMMAND(ID_FILE_EXIT, OnFileExit)
	ON_COMMAND(ID_FILE_OPENPROJECT, OnFileOpenProject)
	ON_COMMAND(ID_BUILD_BEGINBUILD, OnBuildBeginBuild)
	ON_COMMAND(ID_BUILD_STOPBUILD, OnBuildStopBuild)
	ON_WM_INITMENUPOPUP()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTrnGenDlg message handlers

BOOL CTrnGenDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	
	SetWindowText("Delta Force: Black Hawk Down - Terrain Generator - v1.02");
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CTrnGenDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CTrnGenDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CTrnGenDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CTrnGenDlg::OnFileExit() 
{
	if (!g_Build.m_bBuilding)
		OnOK();
	else
		MessageBox("Build is in progress.   If you wish to exit, you must stop the build process using the 'Stop Build' selection in the Build menu.", "C4 Terrain Generator");
}

void CTrnGenDlg::OnClose() 
{
	if (!g_Build.m_bBuilding)
		CDialog::OnClose();
	else
		MessageBox("Build is in progress.   If you wish to exit, you must stop the build process using the 'Stop Build' selection in the Build menu.", "C4 Terrain Generator");
}

/////////////////////////////////////////////////////////////////////////////
// The project file (.tpj): one setting a line, its name and its values,
// separated by blanks or commas ("..." keeps them together). A line that
// starts with / is a comment.

struct ARGS {
	int argc;
	char *argv[30];
};

static char s_szLine[1001];
static ARGS s_Args;

ARGS ParseLine(char *line)
{
	int len;
	int i;
	int quoted;
	int start;
	char *p;

	s_Args.argc = 0;
	if (line != NULL && (len = strlen(line)) != 0)
	{
		if (len > 1000)
			len = 1000;
		for (i = 0; i < len; i++)
			s_szLine[i] = line[i];
		s_szLine[i] = 0;
		quoted = 0;
		start = 1;
		for (i = 0; i <= len; i++)
		{
			p = &s_szLine[i];
			if ((*p == ' ' || *p == ',' || *p == '\t') && !quoted)
			{
				*p = 0;
				start = 1;
			}
			else if (*p == '"' && !quoted)
			{
				quoted = 1;
				*p = 0;
				start = quoted;
			}
			else if (*p == '"')
			{
				quoted = 0;
				start = 1;
				*p = 0;
			}
			else
			{
				if (start)
				{
					s_Args.argv[s_Args.argc] = p;
					s_Args.argc++;
				}
				start = 0;
			}
			if (s_Args.argc >= 30)
				break;
		}
	}
	return s_Args;
}

int CTrnGenDlg::LoadProject(char *filename)
{
	FILE *fp;
	char line[708];			// the frame is 8 bytes larger than for 700 (fgets reads 700)
	ARGS args;
	int result = 0;
	int lineno = 1;

	fp = fopen(filename, "r");
	if (fp == NULL)
		return lineno;
	while (!result)
	{
		if (fgets(line, 700, fp) == NULL)
		{
			result = ProcessArgs(NULL, lineno);
			break;
		}
		*strchr(line, '\n') = 0;
		args = ParseLine(line);
		if (args.argc && args.argv[0][0] != '/')
			result = ProcessArgs(&args, lineno);
		lineno++;
	}
	fclose(fp);
	return result;
}

int CTrnGenDlg::ProcessArgs(ARGS *args, int line)
{
	if (args != NULL)
	{
		if (!stricmp(args->argv[0], "terrainname"))
			m_TerrainName = args->argv[1];
		else if (!stricmp(args->argv[0], "creator"))
			m_Creator = args->argv[1];
		else if (!stricmp(args->argv[0], "path"))
			m_Path = args->argv[1];
		else if (!stricmp(args->argv[0], "depthmap"))
			m_Input = m_Path + args->argv[1];
		else if (!stricmp(args->argv[0], "output"))
		{
			m_Output = m_Path + args->argv[1];
			ChangeExt(m_Output, ".cpt");
		}
		else if (!stricmp(args->argv[0], "lock_topleft"))
		{
			g_Build.m_LockTopLeft[0] = atoi(args->argv[1]);
			g_Build.m_LockTopLeft[1] = atoi(args->argv[2]);
		}
		else if (!stricmp(args->argv[0], "lock_topright"))
		{
			g_Build.m_LockTopRight[0] = atoi(args->argv[1]);
			g_Build.m_LockTopRight[1] = atoi(args->argv[2]);
		}
		else if (!stricmp(args->argv[0], "lock_bottomleft"))
		{
			g_Build.m_LockBottomLeft[0] = atoi(args->argv[1]);
			g_Build.m_LockBottomLeft[1] = atoi(args->argv[2]);
		}
		else if (!stricmp(args->argv[0], "lock_bottomright"))
		{
			g_Build.m_LockBottomRight[0] = atoi(args->argv[1]);
			g_Build.m_LockBottomRight[1] = atoi(args->argv[2]);
		}
	}
	return 0;
}

void CTrnGenDlg::ChangeExt(CString &name, char *ext)
{
	int n = name.ReverseFind('.');
	if (n > 0)
		name = name.Left(n) + ext;
	else
		name += ext;
}

void CTrnGenDlg::AddLog(CString &text)
{
	m_OutputList.AddString(text);
	m_OutputList.SetTopIndex(m_OutputList.GetCount() - 1);
}

void CTrnGenDlg::AddLog(char *text)
{
	m_OutputList.AddString(text);
	m_OutputList.SetTopIndex(m_OutputList.GetCount() - 1);
}

void CTrnGenDlg::OnFileOpenProject() 
{
	CFileDialog dlg(TRUE, "tpj", s_szNull, 0, "Terrain Project Files (*.tpj)|*.tpj||", this);
	char dir[264];

	GetCurrentDirectory(260, dir);
	dlg.m_ofn.lpstrInitialDir = dir;
	if (dlg.DoModal() == IDOK)
	{
		char filename[256];
		strcpy(filename, dlg.GetPathName());
		m_TerrainName.Empty();
		m_Creator.Empty();
		m_Input.Empty();
		m_Output.Empty();
		m_Path.Empty();
		LoadProject(filename);
		UpdateData(FALSE);
		CString text;
		text += "Opening ";
		text += filename;
		AddLog(text);
		m_bProjectLoaded = 1;
		if (m_TerrainName.IsEmpty())
			m_bProjectLoaded = 0;
		if (m_Creator.IsEmpty())
			m_bProjectLoaded = 0;
		if (m_Input.IsEmpty())
			m_bProjectLoaded = 0;
		if (m_Output.IsEmpty())
			m_bProjectLoaded = 0;
		if (m_Path.IsEmpty())
			m_bProjectLoaded = 0;
	}
}

void Log(char *text)
{
	s_pDlg->AddLog(text);
}

void CTrnGenDlg::OnBuildBeginBuild() 
{
	char user[256];
	DWORD size;

	if (!g_Build.m_bBuilding)
	{
		g_bStopBuild = 0;
		s_pDlg = this;
		m_Status1.SetWindowText(s_szNull);
		m_Status2.SetWindowText(s_szNull);
		m_Status3.SetWindowText(s_szNull);
		m_Status4.SetWindowText(s_szNull);
		m_Progress1.SetPos(0);
		m_Progress2.SetPos(0);
		m_Progress3.SetPos(0);
		m_Progress4.SetPos(0);
		g_Build.m_Path = m_Path;
		g_Build.m_DepthMap = m_Input;
		g_Build.m_Output = m_Output;
		g_Build.m_TerrainName = m_TerrainName;
		g_Build.m_Creator = m_Creator;
		size = 255;
		GetUserName(user, &size);
		g_Build.m_User = user;
		g_Build.m_SectorSize = 1024;
		g_Build.m_TileSize = 64;
		AfxBeginThread(BuildThread, this);
	}
}

void CTrnGenDlg::OnBuildStopBuild() 
{
	g_bStopBuild = 1;
	AddLog("Stopping Build....");
}

void CTrnGenDlg::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu) 
{
	UINT flags;

	CDialog::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
	if (!bSysMenu)
	{
		flags = g_Build.m_bBuilding != 0;
		if (!m_bProjectLoaded)
			flags = MF_GRAYED;
		pPopupMenu->EnableMenuItem(ID_BUILD_BEGINBUILD, flags);
		flags = g_Build.m_bBuilding == 0;
		if (!m_bProjectLoaded)
			flags = MF_GRAYED;
		pPopupMenu->EnableMenuItem(ID_BUILD_STOPBUILD, flags);
		pPopupMenu->EnableMenuItem(ID_FILE_SAVEPROJECTAS, MF_GRAYED);
		pPopupMenu->EnableMenuItem(ID_FILE_NEWPROJECT, MF_GRAYED);
	}
}
