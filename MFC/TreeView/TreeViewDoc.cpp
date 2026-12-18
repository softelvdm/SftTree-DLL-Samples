/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "TreeView.h"

#include "TreeViewDoc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CTreeViewDoc

IMPLEMENT_DYNCREATE(CTreeViewDoc, CDocument)

BEGIN_MESSAGE_MAP(CTreeViewDoc, CDocument)
    //{{AFX_MSG_MAP(CTreeViewDoc)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTreeViewDoc construction/destruction

CTreeViewDoc::CTreeViewDoc()
{
}

CTreeViewDoc::~CTreeViewDoc()
{
}

BOOL CTreeViewDoc::OnNewDocument()
{
    if (!CDocument::OnNewDocument())
        return FALSE;

    return TRUE;
}



/////////////////////////////////////////////////////////////////////////////
// CTreeViewDoc serialization

void CTreeViewDoc::Serialize(CArchive& ar)
{
    if (ar.IsStoring())
    {
    }
    else
    {
    }
}

/////////////////////////////////////////////////////////////////////////////
// CTreeViewDoc diagnostics

#ifdef _DEBUG
void CTreeViewDoc::AssertValid() const
{
    CDocument::AssertValid();
}

void CTreeViewDoc::Dump(CDumpContext& dc) const
{
    CDocument::Dump(dc);
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CTreeViewDoc commands
