/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

class CTreeDropTarget : public COleDropTarget
{
    virtual DROPEFFECT OnDragEnter( CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point );
    virtual DROPEFFECT OnDragOver( CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point );
    virtual void OnDragLeave( CWnd* pWnd );
    virtual DROPEFFECT OnDropEx( CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropDefault, DROPEFFECT dropList, CPoint point );
};

class CTreeDropSource : public COleDropSource
{
    virtual SCODE GiveFeedback( DROPEFFECT dropEffect );
    virtual BOOL OnBeginDrag( CWnd* pWnd );
    virtual SCODE QueryContinueDrag( BOOL bEscapePressed, DWORD dwKeyState );
};

class CSampleView : public CView
{
protected: // create from serialization only
    CSampleView();
    DECLARE_DYNCREATE(CSampleView)

public:
    CSampleDoc* GetDocument();
    CTreeDropTarget m_dropTarget;
    CTreeDropSource m_dropSource;
    COleDataSource m_dataSource;

#define IDC_TREE 100                     /* Tree control ID */

    CSftTree m_Tree;                     /* Tree control */
    CBitmap m_aThreeItemBitmaps[3];      /* Three default item bitmaps, see SetBitmaps in online help */
    CBitmap m_OtherItemBitmap;           /* Another item bitmap, see SetBitmaps in online help */
    CBitmap m_CellBitmap;                /* A cell bitmap */
    CBitmap m_RowColBitmap;              /* Row/column bitmap */

    afx_msg void OnLButtonExpandCollapse();
    afx_msg void OnExpandAll();
    afx_msg void OnLButtonDblClkColumnResize();
    afx_msg void OnBeginDrag();

    virtual ~CSampleView();
    virtual void OnDraw(CDC* pDC);  // overridden to draw this view

#ifdef _DEBUG
    virtual void AssertValid() const;
    virtual void Dump(CDumpContext& dc) const;
#endif

    virtual BOOL PreCreateWindow(CREATESTRUCT& cs)
    {
        // Extract class info
        WNDCLASS cls;
        // Allow MFC to register its frame class
        if( !CView::PreCreateWindow(cs) )
            return FALSE;
        VERIFY(GetClassInfo(AfxGetInstanceHandle(), cs.lpszClass, &cls));
        // Turn CS_VREDRAW and CS_HREDRAW off to avoid flicker when resizing the window
        cls.style &= ~(CS_VREDRAW|CS_HREDRAW);
        // Use our own class name to register replacement class
        cs.lpszClass = cls.lpszClassName = _T("SoftelSampleView");
        cs.dwExStyle &= ~WS_EX_CLIENTEDGE; // turn off border
        cs.style &= ~WS_BORDER; // turn off border
        return AfxRegisterClass(&cls);
    }

protected:

// Generated message map functions
    //{{AFX_MSG(CSampleView)
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    //}}AFX_MSG
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in samplvw.cpp
inline CSampleDoc* CSampleView::GetDocument()
   { return (CSampleDoc*)m_pDocument; }
#endif

/////////////////////////////////////////////////////////////////////////////
