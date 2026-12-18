// SimpleDialog.cpp : implementation file
//

#include "stdafx.h"
#include "contentwindows.h"
#include "SimpleDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSimpleDialog dialog


CSimpleDialog::CSimpleDialog(CWnd* pParent /*=NULL*/)
    : CDialog(CSimpleDialog::IDD, pParent)
{
    //{{AFX_DATA_INIT(CSimpleDialog)
        // NOTE: the ClassWizard will add member initialization here
    //}}AFX_DATA_INIT
}


void CSimpleDialog::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CSimpleDialog)
    DDX_Control(pDX, IDC_EDIT1, m_CtlEdit);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSimpleDialog, CDialog)
    //{{AFX_MSG_MAP(CSimpleDialog)
    ON_BN_CLICKED(IDC_CLOSEBUTTON, OnCloseButtonClicked)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSimpleDialog message handlers

void CSimpleDialog::OnCloseButtonClicked() 
{
    CFrameWnd* pMainWindow = STATIC_DOWNCAST(CFrameWnd, AfxGetMainWnd());
    ASSERT_VALID(pMainWindow);

    pMainWindow->SendMessage(WM_COMMAND, MAKEWPARAM(ID_APP_EXIT, 0), NULL);
}

BOOL CSimpleDialog::OnInitDialog() 
{
    CDialog::OnInitDialog();
    
    m_CtlEdit.SetWindowText(_T("A sample edit control"));
    
    return TRUE;
}
