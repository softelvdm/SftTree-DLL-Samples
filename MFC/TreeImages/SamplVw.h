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

#define IDC_TREE    100                 /* Tree control ID */
#define TIMERID                 10      /* Timer ID */

#define PIC_SIZEX               16      /* Width of most pictures */
#define PIC_SIZEY               16      /* Height of most pictures */
#define PIC_SIZEX_COLORSAMPLE   12      /* Width of color samples */
#define PIC_SIZEY_COLORSAMPLE   12      /* Height of color samples */
#define PIC_SIZEX_CHECKBOX      14      /* Width of checkbox */
#define PIC_SIZEY_CHECKBOX      14      /* Height of checkbox */
#define PIC_SIZEX_SORT           8      /* Width of sort direction indicator */
#define PIC_SIZEY_SORT           8      /* Height of sort direction indicator */

    CSftTree m_Tree;                     /* Tree control */
    CBitmap m_OtherItemBitmap;           /* Another item bitmap, see SetBitmaps in online help */

    HICON m_hIconSmall;                  /* a small icon */
    CBitmap m_BitmapSmall;               /* a small bitmap */
    CBitmap m_BitmapLarge;               /* a large bitmap */
    CImageList m_ImgList;                /* Imagelist control */

// In this example, we are using GDI+ images.
// Even though this is a C application, we can embed the images as resources
// and use SftTree's SftTree_LoadGDIPlusImageFromResource function to load them
// from a resource.
// GDI+ images CANNOT be added as BITMAP resources. They are always added with
// a custom resource type, in this example we use "PNG".
    Gdiplus::Image* m_ButtonExpanded;         // GDI+ images for expand/collapse buttons
    Gdiplus::Image* m_ButtonExpandedHot;      // These can simply be cast to (Gdiplus::Image*)
    Gdiplus::Image* m_ButtonCollapsed;
    Gdiplus::Image* m_ButtonCollapsedHot;
    Gdiplus::Image* m_FolderClosed;           // folder item image
    Gdiplus::Image* m_FolderOpen;
    Gdiplus::Image* m_FolderLeaf;

    Gdiplus::Image* m_PNGImage;
    Gdiplus::Image* m_PNGImage2;

    CBitmap m_BitmapClosed;       // Folder images (if GDI+ is not available)
    CBitmap m_BitmapOpen;
    CBitmap m_BitmapLeaf;

    void SetCellPicture(int index, SFT_PICTURE* pPic, int align);
    void SetRowPicture(int index, SFT_PICTURE* pPic);
    void UpdatePictures(int index, SFT_PICTURE* pPic, int align);
    void CopyPictureFromCurrentItem();
    BOOL TogglePicture(SFT_PICTURE* pPic);
    void ToggleItemPicture(int index);
    void ToggleCellPicture(int index);

    BOOL m_fAscending;
    void ShowSortDirection(BOOL fAscending);
    void SortItems(int index, BOOL fAscending);
    void SetSortDirection(BOOL fAscending);

    static int CALLBACK SortCallbackExAscending(HWND hwnd, LPCTSTR lpszString1, LPCTSTR lpszString2,
                      SFTTREE_DWORD_PTR itemData1, SFTTREE_DWORD_PTR itemData2);
    static int CALLBACK SortCallbackExDescending(HWND hwnd, LPCTSTR lpszString1, LPCTSTR lpszString2,
                      SFTTREE_DWORD_PTR itemData1, SFTTREE_DWORD_PTR itemData2);


    /* Handling expanding/collapsing items */
    afx_msg void OnLButtonExpandCollapse();
    afx_msg void OnExpandAll();

    /* Handling column resizing area double-click */
    afx_msg void OnLButtonDblClkColumnResize();

    afx_msg void OnSelChange();
    afx_msg void OnToggleItemPicture();
    afx_msg void OnToggleCellPicture();
    afx_msg void OnSetSortDirection();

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
    afx_msg void OnTimer( UINT_PTR );
    afx_msg void OnDestroy( );
    //}}AFX_MSG
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in samplvw.cpp
inline CSampleDoc* CSampleView::GetDocument()
   { return (CSampleDoc*)m_pDocument; }
#endif

/////////////////////////////////////////////////////////////////////////////
