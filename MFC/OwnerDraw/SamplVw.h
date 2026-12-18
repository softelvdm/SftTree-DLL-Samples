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

    CSftTree m_Tree;                     /* Tree control */
    CBitmap m_aThreeItemBitmaps[3];      /* Three default item bitmaps, see SetBitmaps in online help */
    CBitmap m_OtherItemBitmap;           /* Another item bitmap, see SetBitmaps in online help */

    CFont m_hFontVertical;               /* Vertical font */
    CBitmap m_hBitmap;                   /* Sample bitmap */

    /* Ownerdraw callback routine */
    static BOOL CALLBACK OwnerDrawCallback(HWND hwnd, LPSFTTREE_OWNERDRAW lpInfo, SFTTREE_DWORD_PTR UserData);
    void OwnerDraw_Column_Header(LPSFTTREE_OWNERDRAW lpInfo);
    void OwnerDraw_Cell(LPSFTTREE_OWNERDRAW lpInfo);
    void OwnerDraw_Text(LPSFTTREE_OWNERDRAW lpInfo);

    /* Handling expanding/collapsing items */
    afx_msg void OnLButtonExpandCollapse();
    afx_msg void OnExpandAll();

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
    //}}AFX_MSG
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in samplvw.cpp
inline CSampleDoc* CSampleView::GetDocument()
   { return (CSampleDoc*)m_pDocument; }
#endif

/////////////////////////////////////////////////////////////////////////////
