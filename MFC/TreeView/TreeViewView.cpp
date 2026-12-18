/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "TreeView.h"

#include "TreeViewDoc.h"
#include "TreeViewView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CTreeViewView

IMPLEMENT_DYNCREATE(CTreeViewView, CSftTreeView)

BEGIN_MESSAGE_MAP(CTreeViewView, CSftTreeView)
    //{{AFX_MSG_MAP(CTreeViewView)
    //}}AFX_MSG_MAP
    ON_WM_SETTINGCHANGE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTreeViewView construction/destruction

CTreeViewView::CTreeViewView()
{
}

CTreeViewView::~CTreeViewView()
{
}

BOOL CTreeViewView::PreCreateWindow(CREATESTRUCT& cs)
{
    return CSftTreeView::PreCreateWindow(cs);
}

/////////////////////////////////////////////////////////////////////////////
// CTreeViewView drawing

void CTreeViewView::OnDraw(CDC* pDC)
{
    CTreeViewDoc* pDoc = GetDocument();
    ASSERT_VALID(pDoc);
}

/////////////////////////////////////////////////////////////////////////////
// CTreeViewView diagnostics

#ifdef _DEBUG
void CTreeViewView::AssertValid() const
{
    CSftTreeView::AssertValid();
}

void CTreeViewView::Dump(CDumpContext& dc) const
{
    CSftTreeView::Dump(dc);
}

CTreeViewDoc* CTreeViewView::GetDocument() // non-debug version is inline
{
    ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CTreeViewDoc)));
    return (CTreeViewDoc*)m_pDocument;
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CTreeViewView message handlers

BOOL CTreeViewView::Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext)
{
    if (!CWnd::Create(lpszClassName, lpszWindowName, dwStyle, rect, pParentWnd, nID, pContext))
        return FALSE;

    CSftTree& Tree = GetTreeCtrl();
    Tree.AddString(_T("This sample demonstrates the tree control used "));
    Tree.AddString(_T(" in a View using the sample CSftTreeView class."));
    Tree.AddString(_T(""));
    Tree.AddString(_T(" The sample CSftTreeView class is used in the same manner as MFC's CTreeView"));

    /* Dark mode */
    SftTree_SetDarkMode(GetTreeCtrl().m_hWnd, SFTTREE_DARKMODE_AUTO);

    return TRUE;
}

void CTreeViewView::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
    CSftTreeView::OnSettingChange(uFlags, lpszSection);
    if (lpszSection && lstrcmpW(lpszSection, L"ImmersiveColorSet") == 0)
        GetTreeCtrl().SendMessage(WM_SETTINGCHANGE, uFlags, (LPARAM)lpszSection);
}
