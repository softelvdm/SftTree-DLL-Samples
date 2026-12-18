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
#define IDC_EDIT    101                  // Control ID for the edit control
#define IDC_COMBO   102                  // Control ID for the edit control

    CSftTree m_Tree;                     /* Tree control */
    CBitmap m_aThreeItemBitmaps[3];      /* Three default item bitmaps, see SetBitmaps in online help */
    CBitmap m_OtherItemBitmap;           /* Another item bitmap, see SetBitmaps in online help */
    CBitmap m_CellBitmap;                /* A cell bitmap */
    CBitmap m_RowColBitmap;              /* Row/column bitmap */

    /* Cell Editing */
    int m_editIndex;                     /* Index of item being edited */
    int m_editCol;                       /* Column # being edited */
    CEdit* m_pEdit;                      /* Edit control used for editing */
    CComboBox* m_pCombo;                 /* Combo box control used for editing */

    BOOL CellEditing() { return m_pEdit || m_pCombo; }  // returns True if we're still editing
    void CellNavigation(TCHAR vKey, BYTE vMask);

    void StartEdit(int index, int col);  /* Start cell editing */
    afx_msg void OnStartEdit();          /* Start cell editing */
    afx_msg void OnQuitEdit();           /* Abandon cell editing */
    afx_msg void OnValidateEdit();       /* Validate input */
    afx_msg void OnLButtonDownText();
    afx_msg void OnKeyIntercepted();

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

    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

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
