/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "resource.h"
#include "DialogLayout.h"

struct RECORD {
    int message;                        // index in g_messages
    int number;                         // number shown in the message
    int duration;                       // milliseconds
};

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

class CMainDlg : public CDialog
{
public:
    CMainDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_MAIN };
    CSftTreeSplit m_Tree;

protected:
    HICON m_hIcon;
    CDialogLayout m_Layout;
    ULONGLONG m_startTime;              // time of the first record, in milliseconds
    int m_records;
    int m_levelFilter, m_sourceFilter;  // one bit for each level and source
    BOOL m_fFiltered;                   // m_Items holds the record numbers of the items
    CArray<int, int> m_Items;
    int m_shown;                        // items
    int m_filtered;                     // records the filter has seen
    HICON m_hIcons[4];                  // one for each level

    CString FormatTime(int record);
    int RecordOfItem(int index);
    int ItemOfRecord(int record);
    void FilterRecords();
    static void CALLBACK GetItem(HWND hwndTree, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM* lplpItem);
    static void CALLBACK ReleaseItem(HWND hwndTree, SFTTREE_DWORD_PTR userData, int totCols, LONG index, LPSFTTREE_ITEM lpItem);
    static void CALLBACK ToolTip(HWND hwndTree, LPTSTR lpszText, int type, int index, int col, SFTTREE_DWORD_PTR userData, BOOL* lpfInPlace);
    void ShowDetails();
    void ShowStatus();
    void SelectItem(int index);
    void UpdateCount(int record);
    void FillWindow();
    void SetFilter(int levels, int sources);
    void ShowFilterMenu(int col);
    void FreeIcons();
    void LoadIcons();
    void InitTree();
    BOOL GetSelectedRecord(RECORD& record);

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

    afx_msg void OnFindNext();
    afx_msg void OnTimer(UINT_PTR id);
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint pt);
    afx_msg int OnVKeyToItem(UINT vk, CListBox* pTree, UINT index);
    afx_msg void OnOnlyLevel();
    afx_msg void OnOnlySource();
    afx_msg void OnShowAll();
    afx_msg void OnLevel(UINT id);
    afx_msg void OnSource(UINT id);
    afx_msg void OnTreeSelChange();
    afx_msg void OnTreeFilterButton();
    afx_msg void OnTreeHeader();
    afx_msg void OnTreeResizeDoubleClick();
    afx_msg void OnTreeDpiChanged();
    afx_msg void OnDestroy();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpInfo);
    afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppLayout(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
