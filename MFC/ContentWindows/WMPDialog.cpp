// WMPDialog.cpp : implementation file
//

#include "stdafx.h"
#include "contentwindows.h"
#include "WMPDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CWMPDialog dialog


CWMPDialog::CWMPDialog(CWnd* pParent /*=NULL*/)
    : CDialog(CWMPDialog::IDD, pParent)
{
    //{{AFX_DATA_INIT(CWMPDialog)
        // NOTE: the ClassWizard will add member initialization here
    //}}AFX_DATA_INIT
    m_pCtlWMP1 = NULL;
}


void CWMPDialog::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CWMPDialog)
    DDX_Control(pDX, IDC_WMP1, m_CtlWMP1);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CWMPDialog, CDialog)
    //{{AFX_MSG_MAP(CWMPDialog)
    ON_WM_TIMER()
    ON_WM_SHOWWINDOW()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CWMPDialog message handlers

BOOL CWMPDialog::OnInitDialog()
{
    CDialog::OnInitDialog();

    m_pCtlWMP1 = m_CtlWMP1.GetControlUnknown();
    _ASSERT(m_pCtlWMP1 != NULL);
    if (m_pCtlWMP1 == NULL)
        return TRUE;

    // delay playing the file until the flash control has finished (a few seconds)
    SetTimer(IDTIMER, 7000, NULL);
    return TRUE;
}

void CWMPDialog::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == IDTIMER) {
        KillTimer(IDTIMER);

        CString strFilename, strDrive, strDir;

        GetModuleFileName(NULL, strFilename.GetBuffer(_MAX_PATH+1), _MAX_PATH);
        strFilename.ReleaseBuffer();

        _tsplitpath_s(strFilename, strDrive.GetBuffer(_MAX_DRIVE), _MAX_DRIVE, strDir.GetBuffer(_MAX_PATH), _MAX_PATH, NULL, 0, NULL, 0);
        strDrive.ReleaseBuffer();
        strDir.ReleaseBuffer();
        _tmakepath_s(strFilename.GetBuffer(_MAX_PATH), _MAX_PATH, strDrive, strDir, _T("intermission.wmv"), NULL);
        strFilename.ReleaseBuffer();

        m_pCtlWMP1->URL = _bstr_t(strFilename);

    }
    CDialog::OnTimer(nIDEvent);
}

void CWMPDialog::OnShowWindow(BOOL bShow, UINT nStatus)
{
    CDialog::OnShowWindow(bShow, nStatus);

    // here we make sure that the media stops playing when the control is not visible

    IWMPControlsPtr ctrls = m_pCtlWMP1;
    if (bShow)
        ctrls->play();
    else
        ctrls->pause();
}
