/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "resource.h"
#include "DialogLayout.h"

typedef struct tagTask {
    int level;
    LPCTSTR lpszTask;
    LPCTSTR lpszOwner;
    int due;                            // days from today; parent items show the latest date of their tasks
    int progress;                       // percent; parent items show the average of their tasks
} TASK, * LPTASK;

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

class CMainDlg : public CDialog
{
public:
    CMainDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_MAIN };
    CSftTree m_Tree;

protected:
    HICON m_hIcon;
    CDialogLayout m_Layout;
    HICON m_hIcons[3];                  // expandable, expanded and leaf items
    HFONT m_hBoldFont;                  // parent items

    LPTASK GetTask(int index);
    int Scale(int pixels);
    void LoadResources();
    void ShowTask(int index);
    void UpdateItems();
    void ToggleDone(int index);
    void ShowSelection();
    void SortTasks(int parent);
    void SetItemPictures(BOOL fShow);
    void RegisterPictureSizes();
    void SetAlternateColor(BOOL fOn);
    void SetColumnTooltips(BOOL fOn);
    void InitTree();
    void InitOptions();
    void FillCombo(int id, LPCTSTR* lpszItems, int count, int sel);

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

    afx_msg void OnOption(UINT id);
    afx_msg void OnExpandAll();
    afx_msg void OnCollapseAll();
    afx_msg void OnFitColumns();
    afx_msg void OnSelectionChanged();
    afx_msg void OnButtonClicked();
    afx_msg void OnExpandDependents();
    afx_msg void OnLabelClicked();
    afx_msg void OnHeaderClicked();
    afx_msg void OnFooterClicked();
    afx_msg void OnColumnEdgeDblClk();
    afx_msg void OnColorsChanged();
    afx_msg void OnTreeDpiChanged();
    afx_msg int OnVKeyToItem(UINT vk, CListBox* pTree, UINT index);
    afx_msg void OnDestroy();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpInfo);
    afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppLayout(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
