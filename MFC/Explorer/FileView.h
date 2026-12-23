/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// CFileView view, the tree of folders and files

// The tree control's items point to these.
struct FILEITEM {
    CString strPath;
    BOOL fFolder;
    ULONGLONG size;
    FILETIME modified;
};

class CFileView : public CSftTreeView
{
    DECLARE_DYNCREATE(CFileView)

protected:
    CFileView();

    CFont m_Font;
    CImageList m_Images;                // icons in the size for the monitor
    CMap<int, int, int, int> m_ImageOf; // Windows' number of an icon -> its index in m_Images
    COleDropTarget m_dropTarget;
    CComPtr<IDropTargetHelper> m_pDropHelper;
    CComPtr<IShellItemArray> m_pDropped;
    CString m_strDropFolder;

    CExplorerDoc* GetDocument() const { return (CExplorerDoc*) m_pDocument; }
    FILEITEM* GetItem(int index) const { return (FILEITEM*) GetTreeCtrl().GetItemData(index); }
    int FolderOf(int index) const;
    int FindFolder(LPCTSTR lpszPath) const;
    void SelectOnly(int index);

    int GetImage(const CString& strPath, DWORD attributes, CString& strType);
    void SetImage(int index, int image);
    void LoadFont();
    int AddItem(int index, int level, LPCTSTR lpszName, FILEITEM* pItem, DWORD attributes);
    void AddRoot(LPCTSTR lpszPath);
    void ReadFolder(int index);
    void ExpandFolder(int index);
    void SortFolder(int index);

    void GetSelectedItems(CArray<FILEITEM*>& items) const;
    BOOL GetSelectedData(IDataObject** ppData) const;
    void CopyTo(IUnknown* pItems, const CString& strFolder);
    int GetDropFolder(CPoint pt) const;
    void SetDropFolder(int index);

    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual void OnInitialUpdate();
    virtual DROPEFFECT OnDragEnter(COleDataObject* pDataObject, DWORD keyState, CPoint pt);
    virtual DROPEFFECT OnDragOver(COleDataObject* pDataObject, DWORD keyState, CPoint pt);
    virtual void OnDragLeave();
    virtual BOOL OnDrop(COleDataObject* pDataObject, DROPEFFECT effect, CPoint pt);

    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint pt);
    afx_msg LRESULT OnAppCopy(WPARAM wParam, LPARAM lParam);

    afx_msg void OnOpenItem();
    afx_msg void OnShowInExplorer();
    afx_msg void OnRefresh();
    afx_msg void OnEditCopy();
    afx_msg void OnEditPaste();
    afx_msg void OnUpdateItemCommand(CCmdUI* pCmdUI);
    afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);

    afx_msg void OnTreeButton();
    afx_msg void OnTreeExpand();
    afx_msg void OnTreeSelChange();
    afx_msg void OnTreeHeader();
    afx_msg void OnTreeResizeDoubleClick();
    afx_msg void OnTreeBeginDrag();
    afx_msg void OnTreeDpiChanged();
    DECLARE_MESSAGE_MAP()
};
