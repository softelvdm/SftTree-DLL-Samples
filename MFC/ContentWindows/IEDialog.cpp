// IEDialog.cpp : implementation file
//

#include "stdafx.h"
#include "contentwindows.h"
#include "IEDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CIEDialog dialog


CIEDialog::CIEDialog(CWnd* pParent /*=NULL*/)
    : CDialog(CIEDialog::IDD, pParent)
{
    //{{AFX_DATA_INIT(CIEDialog)
        // NOTE: the ClassWizard will add member initialization here
    //}}AFX_DATA_INIT
    m_pWebBrowser = NULL;
}


void CIEDialog::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CIEDialog)
    DDX_Control(pDX, IDC_EXPLORER1, m_WebBrowser);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CIEDialog, CDialog)
    //{{AFX_MSG_MAP(CIEDialog)
    ON_WM_SIZE()
    ON_WM_ERASEBKGND( )
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CIEDialog message handlers

BOOL CIEDialog::OnInitDialog() 
{
    CDialog::OnInitDialog();
    
    m_pWebBrowser = m_WebBrowser.GetControlUnknown();
    _ASSERT(m_pWebBrowser != NULL);
    if (m_pWebBrowser == NULL)
        return TRUE;

    m_pWebBrowser->Navigate(_T("https://www.softelvdm.com"), 0, NULL, NULL, NULL);
    
    return TRUE;
}

BOOL CIEDialog::OnEraseBkgnd( CDC * )
{
    return TRUE;
}

void CIEDialog::OnSize(UINT nType, int cx, int cy) 
{
    CDialog::OnSize(nType, cx, cy);

    // This dialog adjusts to the containing cell's size, so we have to resize 
    // the web browser control to match.
    if (m_WebBrowser)
        m_WebBrowser.MoveWindow(0, 0, cx, cy, TRUE);
    
}

