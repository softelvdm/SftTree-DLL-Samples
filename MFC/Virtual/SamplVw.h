/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

class CSampleView : public CView
{
protected: // create from serialization only
    CSampleView();
    DECLARE_DYNCREATE(CSampleView)

public:
    CSampleDoc* GetDocument();

#define IDC_TREE    100                  /* Tree control ID */

    CSftTreeSplit m_Tree;                /* Tree control */

    CBitmap m_Item;
    CBitmap m_aThreeItemBitmaps[3];      /* Three default item bitmaps, see SetBitmaps in online help */
    CBitmap m_OtherItemBitmap;           /* Another item bitmap, see SetBitmaps in online help */
    CBitmap m_BgBitmap;                  /* Background bitmap */
    CBitmap m_BgBitmapDark;              /* Background bitmap (dark mode) */
    CBitmap m_CellBitmap;                /* A cell picture */
    CBitmap m_RowBitmap;                 /* Row header picture */
    CBitmap m_RowColBitmap;              /* Row/column picture */

    BOOL m_fFirstDone;

    /* ToolTips callback routine */
    static void CALLBACK ToolTipsCallback(HWND hwnd, LPTSTR lpszBuffer, int type, int index, int column, SFTTREE_DWORD_PTR UserData, BOOL FAR* fInPlace);

    /* Virtual data source callback routines */
    static void CALLBACK VirtualStorageGetItemCallback(HWND hwnd, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM FAR* lplpItem);
    static void CALLBACK VirtualStorageReleaseItemCallback(HWND hwnd, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM lpItem);

    void VGetItem(int totCols, LONG index, LPSFTTREE_ITEM FAR* lplpItem);
    void VReleaseItem(int totCols, LONG index, LPSFTTREE_ITEM lpItem);
    SFTTREE_ITEM m_WorkingItem;          /* Holds current item */

    /* Handling column resizing area double-click */
    afx_msg void OnLButtonDblClkColumnResize();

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
    afx_msg void OnResize();
    //}}AFX_MSG
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in samplvw.cpp
inline CSampleDoc* CSampleView::GetDocument()
   { return (CSampleDoc*)m_pDocument; }
#endif

/////////////////////////////////////////////////////////////////////////////
