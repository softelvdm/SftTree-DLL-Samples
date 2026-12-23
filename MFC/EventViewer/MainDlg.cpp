/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include "stdafx.h"
#include "MainDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

#define WM_APP_LAYOUT   (WM_APP + 1)

/////////////////////////////////////////////////////////////////////////////
// Data

enum { COL_NAME, COL_MODIFIED, COL_SIZE, COL_SHARED, COLUMNS };
enum { KIND_FILE, KIND_FOLDER, KIND_LOCKED, KINDS };    // saved as item data

static const struct {
    int level;
    int kind;
    LPCTSTR lpszName, lpszModified, lpszSize;
    BOOL fShared;
} g_items[] = {
    { 0, KIND_FOLDER, _T("Contracts"), _T("Nov 30, 2026"), _T("") },
    { 1, KIND_FILE, _T("Contoso Services Agreement.docx"), _T("Nov 30, 2026"), _T("84 KB"), TRUE },
    { 1, KIND_FILE, _T("Fabrikam License.pdf"), _T("Jun 12, 2026"), _T("212 KB") },
    { 0, KIND_FOLDER, _T("Invoices"), _T("Dec 18, 2026"), _T("") },
    { 1, KIND_FOLDER, _T("November"), _T("Dec 1, 2026"), _T("") },
    { 2, KIND_FILE, _T("Invoice 10233.pdf"), _T("Nov 9, 2026"), _T("61 KB") },
    { 2, KIND_FILE, _T("Invoice 10234.pdf"), _T("Nov 24, 2026"), _T("58 KB") },
    { 1, KIND_FOLDER, _T("December"), _T("Dec 18, 2026"), _T("") },
    { 2, KIND_FILE, _T("Invoice 10235.pdf"), _T("Dec 18, 2026"), _T("63 KB"), TRUE },
    { 0, KIND_LOCKED, _T("Personnel (locked)"), _T("Oct 5, 2026"), _T("") },
    { 1, KIND_FILE, _T("Salaries.xlsx"), _T("Oct 5, 2026"), _T("140 KB") },
    { 0, KIND_FOLDER, _T("Reports"), _T("Dec 15, 2026"), _T("") },
    { 1, KIND_FILE, _T("Annual Report.docx"), _T("Dec 15, 2026"), _T("1,240 KB"), TRUE },
    { 1, KIND_FILE, _T("Quarterly Results.xlsx"), _T("Oct 14, 2026"), _T("97 KB") },
};
#define ITEMS   _countof(g_items)

int CMainDlg::GetKind(int index)
{
    return (int) m_Tree.GetItemData(index);
}

/////////////////////////////////////////////////////////////////////////////
// Event Log

void CMainDlg::AddEvent(LPCTSTR lpszTitle, LPCTSTR lpszData)
{
    CString strData = lpszData;

    if (m_strLastEvent == lpszTitle) {
        if (m_fLastEventDup)
            return;
        m_fLastEventDup = TRUE;
        strData.Format(_T("Additional %s events ... now suppressed"), lpszTitle);
    } else {
        m_strLastEvent = lpszTitle;
        m_fLastEventDup = FALSE;
    }

    int index = m_Events.InsertItem(m_Events.GetItemCount(), lpszTitle);
    m_Events.SetItemText(index, 1, strData);
    m_Events.SetItemState(-1, 0, LVIS_SELECTED);
    m_Events.SetItemState(index, LVIS_SELECTED, LVIS_SELECTED);
    m_Events.EnsureVisible(index, FALSE);
}

void CMainDlg::ClearEvents()
{
    m_Events.DeleteAllItems();
    m_strLastEvent.Empty();
    m_fLastEventDup = FALSE;
}

// What a notification is about, which tells the function that returns its data
enum {
    ABOUT_NOTHING, ABOUT_ITEM, ABOUT_CELL, ABOUT_CELLAGAIN, ABOUT_EXPAND, ABOUT_HEADER, ABOUT_FOOTER, ABOUT_RESIZE, ABOUT_SELECTION, ABOUT_TOP,
    ABOUT_OFFSET, ABOUT_FLYBY, ABOUT_DRAG, ABOUT_EDIT, ABOUT_KEY, ABOUT_CURSOR, ABOUT_DARKMODE, ABOUT_HIGHCONTRAST, ABOUT_DPI,
};

#define NOTIFICATION(name, about)   { name, _T(#name), about }
#define MOUSE(name, about) \
    NOTIFICATION(SFTTREEN_LBUTTONDOWN_##name, about), NOTIFICATION(SFTTREEN_LBUTTONDBLCLK_##name, about), \
    NOTIFICATION(SFTTREEN_MBUTTONDOWN_##name, about), NOTIFICATION(SFTTREEN_MBUTTONDBLCLK_##name, about), \
    NOTIFICATION(SFTTREEN_RBUTTONDOWN_##name, about), NOTIFICATION(SFTTREEN_RBUTTONDBLCLK_##name, about)

static const struct {
    int code;
    LPCTSTR lpszName;
    int about;
} g_notifications[] = {
    NOTIFICATION(SFTTREEN_SETFOCUS, ABOUT_NOTHING),
    NOTIFICATION(SFTTREEN_KILLFOCUS, ABOUT_NOTHING),
    NOTIFICATION(SFTTREEN_SELCHANGE, ABOUT_SELECTION),
    NOTIFICATION(SFTTREEN_SELCANCEL, ABOUT_SELECTION),
    NOTIFICATION(SFTTREEN_CARETCHANGE, ABOUT_ITEM),
    NOTIFICATION(SFTTREEN_TOPCHANGE, ABOUT_TOP),
    NOTIFICATION(SFTTREEN_OFFSETCHANGE, ABOUT_OFFSET),
    NOTIFICATION(SFTTREEN_BEGINDRAG, ABOUT_DRAG),
    NOTIFICATION(SFTTREEN_DRAGGING, ABOUT_DRAG),
    NOTIFICATION(SFTTREEN_ENDDRAG, ABOUT_DRAG),
    NOTIFICATION(SFTTREEN_CANCELDRAG, ABOUT_DRAG),
    NOTIFICATION(SFTTREEN_COLUMNSIZESTARTED, ABOUT_RESIZE),
    NOTIFICATION(SFTTREEN_COLUMNSIZE, ABOUT_RESIZE),
    NOTIFICATION(SFTTREEN_COLUMNSIZEENDED, ABOUT_RESIZE),
    NOTIFICATION(SFTTREEN_REORDERED, ABOUT_NOTHING),
    NOTIFICATION(SFTTREEN_VALIDATEEDIT, ABOUT_EDIT),
    NOTIFICATION(SFTTREEN_QUITEDIT, ABOUT_EDIT),
    NOTIFICATION(SFTTREEN_KEYINTERCEPTED, ABOUT_KEY),
    NOTIFICATION(SFTTREEN_CONTEXTMENU, ABOUT_CURSOR),
    NOTIFICATION(SFTTREEN_MOUSEENTER, ABOUT_CURSOR),
    NOTIFICATION(SFTTREEN_MOUSEMOVE, ABOUT_CURSOR),
    NOTIFICATION(SFTTREEN_MOUSELEAVE, ABOUT_CURSOR),
    NOTIFICATION(SFTTREEN_FLYBYHIGHLIGHT, ABOUT_FLYBY),
    NOTIFICATION(SFTTREEN_AUTOEXPANDING, ABOUT_EXPAND),
    NOTIFICATION(SFTTREEN_EXPANDALL, ABOUT_EXPAND),
    NOTIFICATION(SFTTREEN_VK_RETURN, ABOUT_ITEM),
    NOTIFICATION(SFTTREEN_DARKMODE_CHANGED, ABOUT_DARKMODE),
    NOTIFICATION(SFTTREEN_HIGHCONTRAST_CHANGED, ABOUT_HIGHCONTRAST),
    NOTIFICATION(SFTTREEN_DPI_CHANGED, ABOUT_DPI),
    NOTIFICATION(SFTTREEN_LBUTTONDOWN_TEXTAGAIN, ABOUT_CELLAGAIN),
    NOTIFICATION(SFTTREEN_MBUTTONDOWN_TEXTAGAIN, ABOUT_CELLAGAIN),
    NOTIFICATION(SFTTREEN_RBUTTONDOWN_TEXTAGAIN, ABOUT_CELLAGAIN),
    NOTIFICATION(SFTTREEN_LBUTTONDBLCLK_COLUMNRES, ABOUT_RESIZE),
    NOTIFICATION(SFTTREEN_MBUTTONDBLCLK_COLUMNRES, ABOUT_RESIZE),
    NOTIFICATION(SFTTREEN_RBUTTONDBLCLK_COLUMNRES, ABOUT_RESIZE),
    MOUSE(LABEL, ABOUT_ITEM),
    MOUSE(PLUSMIN, ABOUT_ITEM),
    MOUSE(TREE, ABOUT_ITEM),
    MOUSE(BUTTON, ABOUT_EXPAND),
    MOUSE(ITEM, ABOUT_ITEM),
    MOUSE(TEXT, ABOUT_CELL),
    MOUSE(CELL, ABOUT_CELL),
    MOUSE(CELLBMP, ABOUT_CELL),
    MOUSE(ROW, ABOUT_ITEM),
    MOUSE(ROWCOLUMN_HEADER, ABOUT_NOTHING),
    MOUSE(ROWCOLUMN_FOOTER, ABOUT_NOTHING),
    MOUSE(COLUMN_HEADER, ABOUT_HEADER),
    MOUSE(COLUMN_FOOTER, ABOUT_FOOTER),
    MOUSE(COLUMN_HEADERDD, ABOUT_HEADER),
    MOUSE(COLUMN_FOOTERDD, ABOUT_FOOTER),
};
#define NOTIFICATIONS   _countof(g_notifications)

CString CMainDlg::ItemName(int index)
{
    CString strText = _T("none");
    if (index >= 0 && index < m_Tree.GetCount())
        m_Tree.GetText(index, COL_NAME, strText);
    return strText;
}

// Logs a notification with the data the application can ask for while it handles it. lpszResult tells what the application does about it.
void CMainDlg::LogNotification(int code, LPCTSTR lpszResult)
{
    CString strName, strTitle, strData;
    int i, index, col;

    if (code == SFTTREEN_MOUSEMOVE && IsDlgButtonChecked(IDC_MOUSEMOVE) != BST_CHECKED)
        return;
    for (i = 0; i < NOTIFICATIONS && g_notifications[i].code != code; ++i)
        ;
    if (i >= NOTIFICATIONS)
        return;                         // notifications kept for earlier versions

    switch (g_notifications[i].about) {
    case ABOUT_ITEM:
        index = m_Tree.GetCaretIndex();
        strName = ItemName(index);
        strData.Format(_T("GetCaretIndex=%d"), index);
        break;
    case ABOUT_CELL:
        index = m_Tree.GetCaretIndex();
        strName = ItemName(index);
        strData.Format(_T("GetCaretIndex=%d GetCaretColumn=%d"), index, m_Tree.GetCaretColumn());
        break;
    case ABOUT_CELLAGAIN:
        if (m_Tree.GetClickAgainPos(&index, &col)) {
            strName = ItemName(index);
            strData.Format(_T("GetClickAgainPos: index=%d realCol=%d"), index, col);
        }
        break;
    case ABOUT_EXPAND:
        index = m_Tree.GetExpandCollapseIndex();
        strName = ItemName(index);
        strData.Format(_T("GetExpandCollapseIndex=%d GetItemExpand=%d"), index, m_Tree.GetItemExpand(index));
        break;
    case ABOUT_SELECTION:
        index = m_Tree.GetCurSel();
        strName = ItemName(index);
        strData.Format(_T("GetCurSel=%d"), index);
        break;
    case ABOUT_TOP:
        strData.Format(_T("GetTopIndex=%d"), m_Tree.GetTopIndex());
        break;
    case ABOUT_OFFSET:
        strData.Format(_T("GetHorizontalOffset=%d"), m_Tree.GetHorizontalOffset());
        break;
    case ABOUT_FLYBY:
        index = m_Tree.GetFlybyIndex();
        strName = ItemName(index);
        strData.Format(_T("GetFlybyIndex=%d"), index);
        break;
    case ABOUT_HEADER:
        strData.Format(_T("GetHeaderButton=%d"), m_Tree.GetHeaderButton());
        break;
    case ABOUT_FOOTER:
        strData.Format(_T("GetFooterButton=%d"), m_Tree.GetFooterButton());
        break;
    case ABOUT_RESIZE:
        strData.Format(_T("GetResizeColumn=%d"), m_Tree.GetResizeColumn());
        break;
    case ABOUT_DRAG: {
        LPSFTTREE_DRAGINFO lpInfo = m_Tree.GetDragInfo();
        index = lpInfo->hwnd == m_Tree.m_hWnd ? m_Tree.GetDropHighlight() : -1;
        strName = ItemName(index);
        strData.Format(_T("SFTTREE_DRAGINFO: index=%d ptDrag=%d,%d fDropOK=%d fControl=%d fShift=%d button=%d"),
            lpInfo->index, (int) lpInfo->ptDrag.x, (int) lpInfo->ptDrag.y, lpInfo->fDropOK, lpInfo->fControl, lpInfo->fShift, lpInfo->button);
        break;
     }
    case ABOUT_EDIT:
        strName = ItemName(m_editIndex);
        break;
    case ABOUT_KEY: {
        TCHAR vk;
        BYTE mask;
        m_Tree.GetKeyHandling(NULL, &vk, &mask);
        strData.Format(_T("GetKeyHandling: virtKey=0x%02X virtMask=0x%02X"), vk, mask);
        break;
     }
    case ABOUT_CURSOR: {
        POINT pt = { 0, 0 };
        GetCursorPos(&pt);
        m_Tree.ScreenToClient(&pt);
        strData.Format(_T("GetCursorPos=%d,%d in the tree control"), (int) pt.x, (int) pt.y);
        break;
     }
    case ABOUT_DARKMODE:
        strData.Format(_T("IsDarkModeActive=%d"), m_Tree.IsDarkModeActive());
        break;
    case ABOUT_HIGHCONTRAST:
        strData.Format(_T("IsHighContrastActive=%d"), m_Tree.IsHighContrastActive());
        break;
    case ABOUT_DPI:
        strData.Format(_T("GetDPI=%d"), m_Tree.GetDPI());
        break;
    }

    strTitle = g_notifications[i].lpszName;
    if (!strName.IsEmpty())
        strTitle += _T(" (") + strName + _T(")");
    if (lpszResult)
        strTitle = strTitle + _T(" - ") + lpszResult;
    AddEvent(strTitle, strData);
}

/////////////////////////////////////////////////////////////////////////////
// Icons

// Windows' own icons are available in every size, so they are sharp at any DPI.
static HICON LoadStockIcon(SHSTOCKICONID id, int size)
{
    SHSTOCKICONINFO info;
    HICON hIcon = NULL;

    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    if (SUCCEEDED(SHGetStockIconInfo(id, SHGSI_ICONLOCATION, &info)))
        SHDefExtractIconW(info.szPath, info.iIcon, 0, &hIcon, NULL, (UINT) size);
    return hIcon;
}

// Loads the icons for the DPI of the monitor that shows the tree control and gives every item its icon.
void CMainDlg::SetItemIcons()
{
    static const SHSTOCKICONID ids[KINDS] = { SIID_DOCNOASSOC, SIID_FOLDER, SIID_LOCK };
    HICON hOldIcons[KINDS];
    SFT_PICTURE pictures[3], picture;
    SFTTREE_CELLINFOPARM info;
    int size = MulDiv(16, m_Tree.GetDPI(), 96);

    for (int i = 0; i < KINDS; ++i) {
        hOldIcons[i] = m_hIcons[i];
        m_hIcons[i] = LoadStockIcon(ids[i], size);
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureIcon(&pictures[i], m_hIcons[KIND_FILE]);
    }
    m_Tree.SetPictures(pictures);    // registers the size
    size = MulDiv(14, m_Tree.GetDPI(), 96);
    memset(&info, 0, sizeof(info));
    info.index = -1;
    Sft_SetPictureCheckBox(&info.Cell.CellPicture1, 0, size, size, TRUE);
    m_Tree.SetCellInfo(&info);

    for (int i = 0; i < m_Tree.GetCount(); ++i) {
        Sft_InitPicture(&picture);
        Sft_SetPictureIcon(&picture, m_hIcons[GetKind(i)]);
        m_Tree.SetItemPicture(i, &picture);
        info.index = i;
        info.iCol = COL_SHARED;
        m_Tree.GetCellInfo(&info);
        if (Sft_IsPictureCheckBox(&info.Cell.CellPicture1)) {
            info.Cell.CellPicture1.Picture.CheckBox.w = info.Cell.CellPicture1.Picture.CheckBox.h = size;
            m_Tree.SetCellInfo(&info);
        }
    }
    for (int i = 0; i < KINDS; ++i)
        if (hOldIcons[i])
            DestroyIcon(hOldIcons[i]);
}

/////////////////////////////////////////////////////////////////////////////
// Editing a Name

void CMainDlg::StartEdit(int index)
{
    CRect rect;
    BYTE keys[256];
    CString strName;

    if (index < 0 || GetKind(index) == KIND_LOCKED)
        return;
    m_Tree.SetCurSel(index);
    m_Tree.MakeCellVisible(index, COL_NAME);
    if (!m_Tree.GetDisplayCellRect(index, COL_NAME, TRUE, &rect, NULL))
        return;
    m_Tree.AdjustCellEditRect(index, COL_NAME, &rect);
    m_Tree.GetText(index, COL_NAME, strName);

    m_editIndex = index;
    m_fEditing = m_Edit.Create(WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, rect, m_Tree.GetCellEditWindow(index, COL_NAME), IDC_EDIT);
    if (!m_fEditing)
        return;
    SftDarkMode_ApplyToControl(m_Edit.m_hWnd);
    m_Edit.SetFont(m_Tree.GetFont());
    m_Edit.SetWindowText(strName);
    m_Edit.LimitText(100);
    m_Edit.SetSel(0, -1);
    m_Edit.ShowWindow(SW_SHOW);
    m_Edit.SetFocus();

    // The tree control sends SFTTREEN_KEYINTERCEPTED for these keys
    memset(keys, 0, sizeof(keys));
    keys[VK_RETURN] = keys[VK_ESCAPE] = SFTTREE_HANDLEPURE;
    m_Tree.SetKeyHandling(keys);
}

BOOL CMainDlg::IsNameValid()
{
    CString strName;
    m_Edit.GetWindowText(strName);
    return !strName.IsEmpty() && strName.FindOneOf(_T("\\/:*?")) < 0;
}

// Ends editing. A name that isn't valid is only discarded, never saved.
void CMainDlg::EndEdit(BOOL fSave)
{
    CString strName;

    if (!m_fEditing)
        return;
    if (fSave && !IsNameValid()) {
        m_Edit.SetFocus();              // the event that ended editing is ignored
        m_Edit.ShowBalloonTip(L"Not a valid name", L"Enter a name without the characters \\ / : * ?", TTI_WARNING);
        return;
    }
    m_Edit.GetWindowText(strName);
    BOOL fFocus = GetFocus() == &m_Edit;
    m_fEditing = FALSE;                 // losing the focus sends SFTTREEN_VALIDATEEDIT again
    m_Edit.DestroyWindow();
    if (fSave)
        m_Tree.SetText(m_editIndex, COL_NAME, strName);
    if (fFocus)
        m_Tree.SetFocus();
}

/////////////////////////////////////////////////////////////////////////////
// Drag and Drop

// Returns the folder an item dropped here goes into, or -1.
int CMainDlg::DropFolder(LPSFTTREE_DRAGINFO lpInfo)
{
    int from = m_Tree.GetCaretIndex();
    POINT pt = lpInfo->ptDrag;
    int index;

    if (lpInfo->hwnd != m_Tree.m_hWnd)
        return -1;
    m_Tree.ScreenToClient(&pt);
    index = m_Tree.CalcIndexFromPointEx(&pt);
    if (index < 0 || index >= m_Tree.GetCount())
        return -1;
    if (GetKind(index) == KIND_FILE)
        index = m_Tree.GetParent(index);
    if (index < 0 || GetKind(index) == KIND_LOCKED)
        return -1;
    if (index >= from && index <= from + m_Tree.GetDependentCount(from, TRUE))
        return -1;                      // a folder can't be moved into itself
    return index;
}

void CMainDlg::Drag()
{
    LPSFTTREE_DRAGINFO lpInfo = m_Tree.GetDragInfo();
    int folder = GetKind(m_Tree.GetCaretIndex()) == KIND_LOCKED ? -1 : DropFolder(lpInfo);

    lpInfo->fDropOK = folder >= 0;
    if (folder != m_Tree.GetDropHighlight()) {
        m_Tree.SetDropHighlight(folder, TRUE);
        if (folder >= 0 && !m_Tree.GetItemExpand(folder))
            m_Tree.StartAutoExpandTimer(folder, FALSE, 700);
        else
            m_Tree.StopAutoExpandTimer();
    }
}

void CMainDlg::EndDrag()
{
    m_Tree.StopAutoExpandTimer();
    m_Tree.SetDropHighlight(-1, FALSE);
}

// Moves an item and its dependents to the end of a folder.
void CMainDlg::MoveToFolder(int from, int folder)
{
    int count = 1 + m_Tree.GetDependentCount(from, TRUE);
    int levels = m_Tree.GetItemLevel(folder) + 1 - m_Tree.GetItemLevel(from);
    int to;

    m_Tree.SetRedraw(FALSE);
    m_Tree.Expand(folder, TRUE, FALSE);
    to = folder + 1 + m_Tree.GetDependentCount(folder, TRUE);
    m_Tree.MoveItems(from, count, to);
    if (to > from)
        to -= count;
    for (int i = to; i < to + count; ++i)
        m_Tree.SetItemLevel(i, m_Tree.GetItemLevel(i) + levels);
    m_Tree.SetCurSel(to);
    m_Tree.SetRedraw(TRUE);
    m_Tree.Invalidate();
}

/////////////////////////////////////////////////////////////////////////////
// Application Logic

void CMainDlg::ToggleShared(int index)
{
    SFTTREE_CELLINFOPARM info;

    info.index = index;
    info.iCol = COL_SHARED;
    m_Tree.GetCellInfo(&info);
    if (Sft_IsPictureCheckBox(&info.Cell.CellPicture1)) {
        info.Cell.CellPicture1.Picture.CheckBox.state = !info.Cell.CellPicture1.Picture.CheckBox.state;
        m_Tree.SetCellInfo(&info);
    }
}

// What the application is about to do, if a notification asks for something it refuses
LPCTSTR CMainDlg::Refusal(int code)
{
    switch (code) {
    case SFTTREEN_LBUTTONDOWN_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_TEXT:
    case SFTTREEN_EXPANDALL:
        if (GetKind(m_Tree.GetExpandCollapseIndex()) == KIND_LOCKED)
            return _T("not expanded, the folder is locked");
        break;
    case SFTTREEN_VALIDATEEDIT:
        if (m_fEditing && !IsNameValid())
            return _T("refused, not a valid name");
        break;
    }
    return NULL;
}

void CMainDlg::OnTreeNotify(int code)
{
    LPCTSTR lpszRefusal = Refusal(code);
    int index;

    if (code == SFTTREEN_BEGINDRAG || code == SFTTREEN_DRAGGING)
        Drag();
    LogNotification(code, lpszRefusal);

    switch (code) {
    case SFTTREEN_LBUTTONDOWN_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_TEXT:
        index = m_Tree.GetExpandCollapseIndex();
        if (lpszRefusal)
            break;
        if (m_Tree.GetItemExpand(index))
            m_Tree.Collapse(index, TRUE);
        else
            m_Tree.Expand(index, TRUE, GetKeyState(VK_CONTROL) < 0);
        break;
    case SFTTREEN_EXPANDALL:
        if (!lpszRefusal)
            m_Tree.Expand(m_Tree.GetExpandCollapseIndex(), TRUE, TRUE);
        break;
    case SFTTREEN_AUTOEXPANDING:
        m_Tree.Expand(m_Tree.GetExpandCollapseIndex(), TRUE, FALSE);
        break;

    case SFTTREEN_LBUTTONDOWN_CELLBMP:
    case SFTTREEN_LBUTTONDBLCLK_CELLBMP:
        ToggleShared(m_Tree.GetCaretIndex());
        break;
    case SFTTREEN_LBUTTONDOWN_COLUMN_HEADER:
    case SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER:
        m_Tree.SetHeaderButton(-1);
        break;
    case SFTTREEN_LBUTTONDBLCLK_COLUMNRES:
        m_Tree.MakeColumnOptimal(m_Tree.GetResizeColumn());
        m_Tree.RecalcHorizontalExtent();
        break;

    case SFTTREEN_LBUTTONDOWN_TEXTAGAIN: {
        int col;
        if (m_Tree.GetClickAgainPos(&index, &col) && col == COL_NAME)
            StartEdit(index);
        break;
     }
    case SFTTREEN_VALIDATEEDIT:
        EndEdit(TRUE);
        break;
    case SFTTREEN_QUITEDIT:
        EndEdit(FALSE);
        break;
    case SFTTREEN_KEYINTERCEPTED: {
        TCHAR vk;
        BYTE mask;
        m_Tree.GetKeyHandling(NULL, &vk, &mask);
        EndEdit(vk == VK_RETURN);
        break;
     }

    case SFTTREEN_ENDDRAG: {
        LPSFTTREE_DRAGINFO lpInfo = m_Tree.GetDragInfo();
        int folder = lpInfo->fDropOK ? DropFolder(lpInfo) : -1;
        EndDrag();
        if (folder >= 0)
            MoveToFolder(m_Tree.GetCaretIndex(), folder);
        break;
     }
    case SFTTREEN_CANCELDRAG:
        EndDrag();
        break;

    case SFTTREEN_DPI_CHANGED:
        SetItemIcons();
        m_Tree.MakeRowHeaderOptimal();
        break;
    }
}

// F2 edits the name of the current item, the Space key changes its check box.
int CMainDlg::OnTreeKey(UINT vk)
{
    CString strData;
    int index = m_Tree.GetCaretIndex();

    strData.Format(_T("wVkey=0x%02X nCaretPos=%d"), vk, index);
    AddEvent(_T("WM_VKEYTOITEM"), strData);
    switch (vk) {
    case VK_F2:
        StartEdit(index);
        return -2;                      // handled
    case VK_SPACE:
        ToggleShared(index);
        return -2;
    }
    return -1;                          // default action
}

/////////////////////////////////////////////////////////////////////////////
// Initialization

void CMainDlg::InitTree()
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 180, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Name") },
        { 90, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Modified") },
        { 70, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, _T("Size") },
        { 60, ES_CENTER, ES_CENTER | SFTTREE_HEADER_UP, _T("Shared") },
    };
    SFTTREE_CONTROL control;

    m_Tree.SetPixelScaling(SFTTREE_PIXELSCALING_STRETCH);
    m_Tree.SetAccessibleName(_T("Documents"));
    m_Tree.SetColumns(COLUMNS, columns);
    for (int i = 0; i < COLUMNS; ++i)
        m_Tree.SetHeader(i, columns[i].lpszTitle);
    m_Tree.SetShowHeader(TRUE);
    m_Tree.SetShowHeaderButtons(TRUE);
    m_Tree.SetReorderColumns(TRUE);
    m_Tree.SetOpenEnded(FALSE);
    m_Tree.SetTreeLineStyle(SFTTREE_TREELINE_AUTOMATIC0);
    m_Tree.SetButtons(SFTTREE_BUTTON_AUTOMATIC3);
    m_Tree.SetShowButtons(TRUE);
    m_Tree.SetShowButton0(TRUE);
    m_Tree.SetShowRowHeader(SFTTREE_ROWSTYLE_BUTTONCOUNT1);
    m_Tree.SetShowGrid(TRUE);
    m_Tree.SetGridStyle(SFTTREE_GRID_HORZ);
    m_Tree.SetShowTruncated(TRUE);
    m_Tree.SetSelectionStyle(SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE);
    m_Tree.SetSelectionArea(SFTTREE_SELECTIONAREA_ALL);
    m_Tree.SetUpdateCaretExpandCollapse(FALSE);
    m_Tree.SetDragType(SFTTREE_DRAG_PIXELIMM);
    m_Tree.SetDragBitmaps(TRUE);
    m_Tree.SetDropHighlightStyle(SFTTREE_DROPHIGHLIGHT_ONTOP);
    m_Tree.SetDarkMode(SFTTREE_DARKMODE_AUTO);
    m_Tree.SetHighContrastMode(SFTTREE_HIGHCONTRAST_AUTO);
    control.cbSize = sizeof(control);
    m_Tree.GetControlInfo(&control);
    control.iFlybyStyle = SFTTREE_FLYBY_ALLCOLUMNS;
    m_Tree.SetControlInfo(&control);

    for (int i = 0; i < ITEMS; ++i) {
        int index = m_Tree.AddString(g_items[i].lpszName);
        m_Tree.SetItemLevel(index, g_items[i].level);
        m_Tree.SetText(index, COL_MODIFIED, g_items[i].lpszModified);
        m_Tree.SetText(index, COL_SIZE, g_items[i].lpszSize);
        m_Tree.SetItemData(index, (SFTTREE_DWORD_PTR) g_items[i].kind);
        if (g_items[i].kind == KIND_FILE) {
            SFTTREE_CELLINFOPARM info;
            info.index = index;
            info.iCol = COL_SHARED;
            m_Tree.GetCellInfo(&info);
            Sft_SetPictureCheckBox(&info.Cell.CellPicture1, g_items[i].fShared, 14, 14, TRUE);
            info.Cell.flag = SFTTREE_BMP_LEFT;
            m_Tree.SetCellInfo(&info);
        }
    }
    SetItemIcons();
    for (int i = 0; i < m_Tree.GetCount(); ++i)
        if (GetKind(i) == KIND_LOCKED)
            m_Tree.Collapse(i, TRUE);
    m_Tree.MakeRowHeaderOptimal();
    m_Tree.RecalcHorizontalExtent();
    m_Tree.SetCurSel(0);
}

/////////////////////////////////////////////////////////////////////////////
// Layout

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const CDialogLayout::ANCHOR g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 40 },
    { IDC_EVENTS, 0, 40, 100, 100 },
    { IDC_MOUSEMOVE, 100, 40, 100, 40 },
    { IDC_CLEAR, 100, 40, 100, 40 },
    { 0, 100, 0, 100, 0 },              // all others
};

/////////////////////////////////////////////////////////////////////////////
// CEventList list view

void CEventList::Init()
{
    SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    InsertColumn(0, _T("Event"));
    InsertColumn(1, _T("Event Data"));
}

void CEventList::ApplyColors()
{
    BOOL fDark = SftDarkMode_IsActive();
    COLORREF back = fDark ? SFTDARKMODE_BG_COLOR : GetSysColor(COLOR_WINDOW);
    SetBkColor(back);
    SetTextBkColor(back);
    SetTextColor(fDark ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_WINDOWTEXT));
    SetWindowTheme(GetHeaderCtrl()->m_hWnd, fDark ? L"DarkMode_ItemsView" : NULL, NULL);
    Invalidate();
}

void CEventList::SizeColumns()
{
    CRect rect;
    GetClientRect(&rect);
    SetColumnWidth(0, rect.Width() * 48 / 100);
    SetColumnWidth(1, LVSCW_AUTOSIZE_USEHEADER);
}

// The dark header keeps its dark text, so the text color is set when the header is drawn.
BOOL CEventList::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    LPNMCUSTOMDRAW lpDraw = (LPNMCUSTOMDRAW) lParam;
    if (lpDraw->hdr.code == NM_CUSTOMDRAW && SftDarkMode_IsActive()) {
        if (lpDraw->dwDrawStage == CDDS_PREPAINT) {
            *pResult = CDRF_NOTIFYITEMDRAW;
            return TRUE;
        }
        if (lpDraw->dwDrawStage == CDDS_ITEMPREPAINT)
            ::SetTextColor(lpDraw->hdc, SFTDARKMODE_TEXT_COLOR);
    }
    return CListCtrl::OnNotify(wParam, lParam, pResult);
}

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_BN_CLICKED(IDC_CLEAR, OnClear)
    ON_WM_VKEYTOITEM()
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_MESSAGE(WM_DPICHANGED, OnDpiChanged)
    ON_MESSAGE(WM_APP_LAYOUT, OnAppLayout)
END_MESSAGE_MAP()

CMainDlg::CMainDlg(CWnd* pParent) : CDialog(CMainDlg::IDD, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    memset(m_hIcons, 0, sizeof(m_hIcons));
    m_fEditing = FALSE;
    m_editIndex = -1;
    m_fLastEventDup = FALSE;
}

void CMainDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE, m_Tree);
    DDX_Control(pDX, IDC_EVENTS, m_Events);
}

LRESULT CMainDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    // SftDarkMode handles WM_CTLCOLOR*, WM_ERASEBKGND and other messages in dark mode
    INT_PTR dmResult;
    BOOL fHandled = SftDarkMode_HandleDialogMessage(m_hWnd, message, wParam, lParam, &dmResult);
    if (message == WM_SETTINGCHANGE)
        m_Events.ApplyColors();         // dark mode may have changed
    if (fHandled)
        return dmResult;
    return CDialog::WindowProc(message, wParam, lParam);
}

BOOL CMainDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    SetIcon(m_hIcon, TRUE);

    m_Events.Init();
    InitTree();
    SetDlgItemText(IDC_HELPTEXT,
        _T("The tree control sends its notifications to its parent window, which lists them below with the data it can ask for.\n\n")
        _T("- Expand folders. The locked folder stays closed.\n")
        _T("- Drag files and folders into another folder.\n")
        _T("- Press F2, or click the name of the selected item again, to change it. The characters \\ / : * ? are refused.\n")
        _T("- Click a check box or press Space to share a file.\n")
        _T("- Use the column headers and the other mouse buttons."));
    SftDarkMode_ApplyToDialog(m_hWnd);
    m_Events.ApplyColors();
    m_Layout.Init(this, g_anchors, m_Tree.GetDPI());
    m_Events.SizeColumns();
    CenterWindow();
    ClearEvents();
    return TRUE;
}

void CMainDlg::OnOK()
{
    // the Enter key doesn't close the dialog
}

void CMainDlg::OnDestroy()
{
    for (int i = 0; i < KINDS; ++i)
        if (m_hIcons[i])
            DestroyIcon(m_hIcons[i]);
    CDialog::OnDestroy();
}

void CMainDlg::OnSize(UINT type, int cx, int cy)
{
    CDialog::OnSize(type, cx, cy);
    if (m_Tree.m_hWnd)
        OnAppLayout(0, 0);
}

void CMainDlg::OnGetMinMaxInfo(MINMAXINFO* lpInfo)
{
    CDialog::OnGetMinMaxInfo(lpInfo);
    if (m_Tree.m_hWnd)
        m_Layout.GetMinSize(m_Tree.GetDPI(), lpInfo->ptMinTrackSize);
}

LRESULT CMainDlg::OnDpiChanged(WPARAM wParam, LPARAM lParam)
{
    PostMessage(WM_APP_LAYOUT);         // after Windows has moved the controls
    return Default();
}

LRESULT CMainDlg::OnAppLayout(WPARAM wParam, LPARAM lParam)
{
    m_Layout.Apply(m_Tree.GetDPI());
    m_Events.SizeColumns();
    return 0;
}

// This sample logs every notification, so it handles them all in one place. Usually, the message map has an entry such as
// ON_SFTTREEN_SELCHANGE(IDC_TREE, OnSelChange) for each one that is needed.
BOOL CMainDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
    if (LOWORD(wParam) == IDC_TREE && lParam) {
        OnTreeNotify(HIWORD(wParam));
        return TRUE;
    }
    return CDialog::OnCommand(wParam, lParam);
}

void CMainDlg::OnClear()
{
    ClearEvents();
}

int CMainDlg::OnVKeyToItem(UINT vk, CListBox* pTree, UINT index)
{
    return OnTreeKey(vk);
}
