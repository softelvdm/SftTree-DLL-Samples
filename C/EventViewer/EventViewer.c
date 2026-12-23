/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>

#include "SftTree.h"                    /* SftTree/DLL Header File */

#define SFTDARKMODE_IMPLEMENTATION
#include "SftDarkMode.h"                /* Dark mode support */

#include "resource.h"                   // application resources

#define WM_APP_LAYOUT   (WM_APP + 1)

HINSTANCE g_hInst;                      // App Instance Handle

/**********************************************************************/
/*                               Data                                 */
/**********************************************************************/

enum { COL_NAME, COL_MODIFIED, COL_SIZE, COL_SHARED, COLUMNS };
enum { KIND_FILE, KIND_FOLDER, KIND_LOCKED, KINDS };    // saved as item data

static const struct {
    int level;
    int kind;
    LPCTSTR lpszName, lpszModified, lpszSize;
    BOOL fShared;
} g_items[] = {
    { 0, KIND_FOLDER, TEXT("Contracts"), TEXT("Nov 30, 2026"), TEXT("") },
    { 1, KIND_FILE, TEXT("Contoso Services Agreement.docx"), TEXT("Nov 30, 2026"), TEXT("84 KB"), TRUE },
    { 1, KIND_FILE, TEXT("Fabrikam License.pdf"), TEXT("Jun 12, 2026"), TEXT("212 KB") },
    { 0, KIND_FOLDER, TEXT("Invoices"), TEXT("Dec 18, 2026"), TEXT("") },
    { 1, KIND_FOLDER, TEXT("November"), TEXT("Dec 1, 2026"), TEXT("") },
    { 2, KIND_FILE, TEXT("Invoice 10233.pdf"), TEXT("Nov 9, 2026"), TEXT("61 KB") },
    { 2, KIND_FILE, TEXT("Invoice 10234.pdf"), TEXT("Nov 24, 2026"), TEXT("58 KB") },
    { 1, KIND_FOLDER, TEXT("December"), TEXT("Dec 18, 2026"), TEXT("") },
    { 2, KIND_FILE, TEXT("Invoice 10235.pdf"), TEXT("Dec 18, 2026"), TEXT("63 KB"), TRUE },
    { 0, KIND_LOCKED, TEXT("Personnel (locked)"), TEXT("Oct 5, 2026"), TEXT("") },
    { 1, KIND_FILE, TEXT("Salaries.xlsx"), TEXT("Oct 5, 2026"), TEXT("140 KB") },
    { 0, KIND_FOLDER, TEXT("Reports"), TEXT("Dec 15, 2026"), TEXT("") },
    { 1, KIND_FILE, TEXT("Annual Report.docx"), TEXT("Dec 15, 2026"), TEXT("1,240 KB"), TRUE },
    { 1, KIND_FILE, TEXT("Quarterly Results.xlsx"), TEXT("Oct 14, 2026"), TEXT("97 KB") },
};
#define ITEMS   ((int) (sizeof(g_items) / sizeof(g_items[0])))

static int GetKind(HWND hwndTree, int index)
{
    return (int) SftTree_GetItemData(hwndTree, index);
}

/**********************************************************************/
/*                             Event Log                              */
/**********************************************************************/

static TCHAR g_szLastEvent[300];        // the last event logged, so repeated events are collapsed
static BOOL g_fLastEventDup;

static void AddEvent(HWND hwndDlg, LPCTSTR lpszTitle, LPCTSTR lpszData)
{
    HWND hwndList = GetDlgItem(hwndDlg, IDC_EVENTS);
    TCHAR szSuppressed[400];
    LVITEM item;
    int index;

    if (lstrcmp(g_szLastEvent, lpszTitle) == 0) {
        if (g_fLastEventDup)
            return;
        g_fLastEventDup = TRUE;
        wsprintf(szSuppressed, TEXT("Additional %s events ... now suppressed"), lpszTitle);
        lpszData = szSuppressed;
    } else {
        lstrcpyn(g_szLastEvent, lpszTitle, 300);
        g_fLastEventDup = FALSE;
    }

    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = ListView_GetItemCount(hwndList);
    item.pszText = (LPTSTR) lpszTitle;
    index = ListView_InsertItem(hwndList, &item);
    ListView_SetItemText(hwndList, index, 1, (LPTSTR) lpszData);
    ListView_SetItemState(hwndList, -1, 0, LVIS_SELECTED);
    ListView_SetItemState(hwndList, index, LVIS_SELECTED, LVIS_SELECTED);
    ListView_EnsureVisible(hwndList, index, FALSE);
}

static void ClearEvents(HWND hwndDlg)
{
    ListView_DeleteAllItems(GetDlgItem(hwndDlg, IDC_EVENTS));
    g_szLastEvent[0] = 0;
    g_fLastEventDup = FALSE;
}

// What a notification is about, which tells the function that returns its data
enum {
    ABOUT_NOTHING, ABOUT_ITEM, ABOUT_CELL, ABOUT_CELLAGAIN, ABOUT_EXPAND, ABOUT_HEADER, ABOUT_FOOTER, ABOUT_RESIZE, ABOUT_SELECTION, ABOUT_TOP,
    ABOUT_OFFSET, ABOUT_FLYBY, ABOUT_DRAG, ABOUT_EDIT, ABOUT_KEY, ABOUT_CURSOR, ABOUT_DARKMODE, ABOUT_HIGHCONTRAST, ABOUT_DPI,
};

#define NOTIFICATION(name, about)   { name, TEXT(#name), about }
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
#define NOTIFICATIONS   ((int) (sizeof(g_notifications) / sizeof(g_notifications[0])))

static HWND g_hwndEdit;                 // edit control while a name is edited
static int g_editIndex;

static void ItemName(HWND hwndTree, int index, LPTSTR lpszText)
{
    if (index >= 0 && index < SftTree_GetCount(hwndTree))
        SftTree_GetTextCol(hwndTree, index, COL_NAME, lpszText);
    else
        lstrcpy(lpszText, TEXT("none"));
}

// Logs a notification with the data the application can ask for while it handles it. lpszResult tells what the application does about it.
static void LogNotification(HWND hwndDlg, HWND hwndTree, int code, LPCTSTR lpszResult)
{
    TCHAR szName[200], szTitle[300], szData[400];
    int i, index, col;

    if (code == SFTTREEN_MOUSEMOVE && IsDlgButtonChecked(hwndDlg, IDC_MOUSEMOVE) != BST_CHECKED)
        return;
    for (i = 0; i < NOTIFICATIONS && g_notifications[i].code != code; ++i)
        ;
    if (i >= NOTIFICATIONS)
        return;                         // notifications kept for earlier versions

    szName[0] = szData[0] = 0;
    switch (g_notifications[i].about) {
    case ABOUT_ITEM:
        index = SftTree_GetCaretIndex(hwndTree);
        ItemName(hwndTree, index, szName);
        wsprintf(szData, TEXT("GetCaretIndex=%d"), index);
        break;
    case ABOUT_CELL:
        index = SftTree_GetCaretIndex(hwndTree);
        ItemName(hwndTree, index, szName);
        wsprintf(szData, TEXT("GetCaretIndex=%d GetCaretColumn=%d"), index, SftTree_GetCaretColumn(hwndTree));
        break;
    case ABOUT_CELLAGAIN:
        if (SftTree_GetClickAgainPos(hwndTree, &index, &col)) {
            ItemName(hwndTree, index, szName);
            wsprintf(szData, TEXT("GetClickAgainPos: index=%d realCol=%d"), index, col);
        }
        break;
    case ABOUT_EXPAND:
        index = SftTree_GetExpandCollapseIndex(hwndTree);
        ItemName(hwndTree, index, szName);
        wsprintf(szData, TEXT("GetExpandCollapseIndex=%d GetItemExpand=%d"), index, SftTree_GetItemExpand(hwndTree, index));
        break;
    case ABOUT_SELECTION:
        index = SftTree_GetCurSel(hwndTree);
        ItemName(hwndTree, index, szName);
        wsprintf(szData, TEXT("GetCurSel=%d"), index);
        break;
    case ABOUT_TOP:
        wsprintf(szData, TEXT("GetTopIndex=%d"), SftTree_GetTopIndex(hwndTree));
        break;
    case ABOUT_OFFSET:
        wsprintf(szData, TEXT("GetHorizontalOffset=%d"), SftTree_GetHorizontalOffset(hwndTree));
        break;
    case ABOUT_FLYBY:
        index = SftTree_GetFlybyIndex(hwndTree);
        ItemName(hwndTree, index, szName);
        wsprintf(szData, TEXT("GetFlybyIndex=%d"), index);
        break;
    case ABOUT_HEADER:
        wsprintf(szData, TEXT("GetHeaderButton=%d"), SftTree_GetHeaderButton(hwndTree));
        break;
    case ABOUT_FOOTER:
        wsprintf(szData, TEXT("GetFooterButton=%d"), SftTree_GetFooterButton(hwndTree));
        break;
    case ABOUT_RESIZE:
        wsprintf(szData, TEXT("GetResizeColumn=%d"), SftTree_GetResizeColumn(hwndTree));
        break;
    case ABOUT_DRAG: {
        LPSFTTREE_DRAGINFO lpInfo = SftTree_GetDragInfo(hwndTree);
        index = lpInfo->hwnd == hwndTree ? SftTree_GetDropHighlight(hwndTree) : -1;
        ItemName(hwndTree, index, szName);
        wsprintf(szData, TEXT("SFTTREE_DRAGINFO: index=%d ptDrag=%d,%d fDropOK=%d fControl=%d fShift=%d button=%d"),
            lpInfo->index, (int) lpInfo->ptDrag.x, (int) lpInfo->ptDrag.y, lpInfo->fDropOK, lpInfo->fControl, lpInfo->fShift, lpInfo->button);
        break;
     }
    case ABOUT_EDIT:
        ItemName(hwndTree, g_editIndex, szName);
        break;
    case ABOUT_KEY: {
        TCHAR vk;
        BYTE mask;
        SftTree_GetKeyHandling(hwndTree, NULL, &vk, &mask);
        wsprintf(szData, TEXT("GetKeyHandling: virtKey=0x%02X virtMask=0x%02X"), vk, mask);
        break;
     }
    case ABOUT_CURSOR: {
        POINT pt = { 0, 0 };
        GetCursorPos(&pt);
        ScreenToClient(hwndTree, &pt);
        wsprintf(szData, TEXT("GetCursorPos=%d,%d in the tree control"), (int) pt.x, (int) pt.y);
        break;
     }
    case ABOUT_DARKMODE:
        wsprintf(szData, TEXT("IsDarkModeActive=%d"), SftTree_IsDarkModeActive(hwndTree));
        break;
    case ABOUT_HIGHCONTRAST:
        wsprintf(szData, TEXT("IsHighContrastActive=%d"), SftTree_IsHighContrastActive(hwndTree));
        break;
    case ABOUT_DPI:
        wsprintf(szData, TEXT("GetDPI=%d"), SftTree_GetDPI(hwndTree));
        break;
    }

    lstrcpy(szTitle, g_notifications[i].lpszName);
    if (szName[0])
        wsprintf(szTitle + lstrlen(szTitle), TEXT(" (%s)"), szName);
    if (lpszResult)
        wsprintf(szTitle + lstrlen(szTitle), TEXT(" - %s"), lpszResult);
    AddEvent(hwndDlg, szTitle, szData);
}

/**********************************************************************/
/*                              Icons                                 */
/**********************************************************************/

static HICON g_hIcons[KINDS];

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
static void SetItemIcons(HWND hwndTree)
{
    static const SHSTOCKICONID ids[KINDS] = { SIID_DOCNOASSOC, SIID_FOLDER, SIID_LOCK };
    HICON hOldIcons[KINDS];
    SFT_PICTURE pictures[3], picture;
    SFTTREE_CELLINFOPARM info;
    int size = MulDiv(16, SftTree_GetDPI(hwndTree), 96);
    int i;

    for (i = 0; i < KINDS; ++i) {
        hOldIcons[i] = g_hIcons[i];
        g_hIcons[i] = LoadStockIcon(ids[i], size);
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureIcon(&pictures[i], g_hIcons[KIND_FILE]);
    }
    SftTree_SetPictures(hwndTree, pictures);    // registers the size
    size = MulDiv(14, SftTree_GetDPI(hwndTree), 96);
    memset(&info, 0, sizeof(info));
    info.index = -1;
    Sft_SetPictureCheckBox(&info.Cell.CellPicture1, 0, size, size, TRUE);
    SftTree_SetCellInfo(hwndTree, &info);

    for (i = 0; i < SftTree_GetCount(hwndTree); ++i) {
        Sft_InitPicture(&picture);
        Sft_SetPictureIcon(&picture, g_hIcons[GetKind(hwndTree, i)]);
        SftTree_SetItemPicture(hwndTree, i, &picture);
        info.index = i;
        info.iCol = COL_SHARED;
        SftTree_GetCellInfo(hwndTree, &info);
        if (Sft_IsPictureCheckBox(&info.Cell.CellPicture1)) {
            info.Cell.CellPicture1.Picture.CheckBox.w = info.Cell.CellPicture1.Picture.CheckBox.h = size;
            SftTree_SetCellInfo(hwndTree, &info);
        }
    }
    for (i = 0; i < KINDS; ++i)
        if (hOldIcons[i])
            DestroyIcon(hOldIcons[i]);
}

/**********************************************************************/
/*                         Editing a Name                             */
/**********************************************************************/

static void StartEdit(HWND hwndTree, int index)
{
    RECT rect;
    BYTE keys[256];
    TCHAR szName[200];

    if (index < 0 || GetKind(hwndTree, index) == KIND_LOCKED)
        return;
    SftTree_SetCurSel(hwndTree, index);
    SftTree_MakeCellVisible(hwndTree, index, COL_NAME);
    if (!SftTree_GetDisplayCellRect(hwndTree, index, COL_NAME, TRUE, &rect, NULL))
        return;
    SftTree_AdjustCellEditRect(hwndTree, index, COL_NAME, &rect);
    SftTree_GetTextCol(hwndTree, index, COL_NAME, szName);

    g_editIndex = index;
    g_hwndEdit = CreateWindow(TEXT("EDIT"), szName, WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, rect.left, rect.top,
        rect.right - rect.left, rect.bottom - rect.top, SftTree_GetCellEditWindow(hwndTree, index, COL_NAME),
        (HMENU) IDC_EDIT, g_hInst, NULL);
    if (!g_hwndEdit)
        return;
    SftDarkMode_ApplyToControl(g_hwndEdit);
    SendMessage(g_hwndEdit, WM_SETFONT, (WPARAM) SendMessage(hwndTree, WM_GETFONT, 0, 0), 0);
    Edit_LimitText(g_hwndEdit, 100);
    Edit_SetSel(g_hwndEdit, 0, -1);
    ShowWindow(g_hwndEdit, SW_SHOW);
    SetFocus(g_hwndEdit);

    // The tree control sends SFTTREEN_KEYINTERCEPTED for these keys
    memset(keys, 0, sizeof(keys));
    keys[VK_RETURN] = keys[VK_ESCAPE] = SFTTREE_HANDLEPURE;
    SftTree_SetKeyHandling(hwndTree, keys);
}

static BOOL IsNameValid(void)
{
    TCHAR szName[200];
    LPCTSTR p;

    if (!GetWindowText(g_hwndEdit, szName, 200))
        return FALSE;
    for (p = szName; *p; ++p)
        if (*p == TEXT('\\') || *p == TEXT('/') || *p == TEXT(':') || *p == TEXT('*') || *p == TEXT('?'))
            return FALSE;
    return TRUE;
}

// Ends editing. A name that isn't valid is only discarded, never saved.
static void EndEdit(HWND hwndTree, BOOL fSave)
{
    TCHAR szName[200];
    HWND hwndEdit = g_hwndEdit;
    BOOL fFocus = GetFocus() == hwndEdit;

    if (!hwndEdit)
        return;
    if (fSave && !IsNameValid()) {
        EDITBALLOONTIP tip = { sizeof(tip), L"Not a valid name", L"Enter a name without the characters \\ / : * ?", TTI_WARNING };
        SetFocus(hwndEdit);             // the event that ended editing is ignored
        Edit_ShowBalloonTip(hwndEdit, &tip);
        return;
    }
    GetWindowText(hwndEdit, szName, 200);
    g_hwndEdit = NULL;
    DestroyWindow(hwndEdit);
    if (fSave)
        SftTree_SetTextCol(hwndTree, g_editIndex, COL_NAME, szName);
    if (fFocus)
        SetFocus(hwndTree);
}

/**********************************************************************/
/*                          Drag and Drop                             */
/**********************************************************************/

// Returns the folder an item dropped here goes into, or -1.
static int DropFolder(HWND hwndTree, LPSFTTREE_DRAGINFO lpInfo)
{
    int from = SftTree_GetCaretIndex(hwndTree);
    POINT pt = lpInfo->ptDrag;
    int index;

    if (lpInfo->hwnd != hwndTree)
        return -1;
    ScreenToClient(hwndTree, &pt);
    index = SftTree_CalcIndexFromPointEx(hwndTree, &pt);
    if (index < 0 || index >= SftTree_GetCount(hwndTree))
        return -1;
    if (GetKind(hwndTree, index) == KIND_FILE)
        index = SftTree_GetParent(hwndTree, index);
    if (index < 0 || GetKind(hwndTree, index) == KIND_LOCKED)
        return -1;
    if (index >= from && index <= from + SftTree_GetDependentCount(hwndTree, from, TRUE))
        return -1;                      // a folder can't be moved into itself
    return index;
}

static void Drag(HWND hwndTree)
{
    LPSFTTREE_DRAGINFO lpInfo = SftTree_GetDragInfo(hwndTree);
    int folder = GetKind(hwndTree, SftTree_GetCaretIndex(hwndTree)) == KIND_LOCKED ? -1 : DropFolder(hwndTree, lpInfo);

    lpInfo->fDropOK = folder >= 0;
    if (folder != SftTree_GetDropHighlight(hwndTree)) {
        SftTree_SetDropHighlight(hwndTree, folder, TRUE);
        if (folder >= 0 && !SftTree_GetItemExpand(hwndTree, folder))
            SftTree_StartAutoExpandTimer(hwndTree, folder, FALSE, 700);
        else
            SftTree_StopAutoExpandTimer(hwndTree);
    }
}

static void EndDrag(HWND hwndTree)
{
    SftTree_StopAutoExpandTimer(hwndTree);
    SftTree_SetDropHighlight(hwndTree, -1, FALSE);
}

// Moves an item and its dependents to the end of a folder.
static void MoveToFolder(HWND hwndTree, int from, int folder)
{
    int count = 1 + SftTree_GetDependentCount(hwndTree, from, TRUE);
    int levels = SftTree_GetItemLevel(hwndTree, folder) + 1 - SftTree_GetItemLevel(hwndTree, from);
    int to, i;

    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    SftTree_Expand(hwndTree, folder, TRUE, FALSE);
    to = folder + 1 + SftTree_GetDependentCount(hwndTree, folder, TRUE);
    SftTree_MoveItems(hwndTree, from, count, to);
    if (to > from)
        to -= count;
    for (i = to; i < to + count; ++i)
        SftTree_SetItemLevel(hwndTree, i, SftTree_GetItemLevel(hwndTree, i) + levels);
    SftTree_SetCurSel(hwndTree, to);
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwndTree, NULL, TRUE);
}

/**********************************************************************/
/*                         Application Logic                          */
/**********************************************************************/

static void ToggleShared(HWND hwndTree, int index)
{
    SFTTREE_CELLINFOPARM info;

    info.index = index;
    info.iCol = COL_SHARED;
    SftTree_GetCellInfo(hwndTree, &info);
    if (Sft_IsPictureCheckBox(&info.Cell.CellPicture1)) {
        info.Cell.CellPicture1.Picture.CheckBox.state = !info.Cell.CellPicture1.Picture.CheckBox.state;
        SftTree_SetCellInfo(hwndTree, &info);
    }
}

// What the application is about to do, if a notification asks for something it refuses
static LPCTSTR Refusal(HWND hwndTree, int code)
{
    switch (code) {
    case SFTTREEN_LBUTTONDOWN_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_TEXT:
    case SFTTREEN_EXPANDALL:
        if (GetKind(hwndTree, SftTree_GetExpandCollapseIndex(hwndTree)) == KIND_LOCKED)
            return TEXT("not expanded, the folder is locked");
        break;
    case SFTTREEN_VALIDATEEDIT:
        if (g_hwndEdit && !IsNameValid())
            return TEXT("refused, not a valid name");
        break;
    }
    return NULL;
}

static void OnTreeNotify(HWND hwndDlg, HWND hwndTree, int code)
{
    LPCTSTR lpszRefusal = Refusal(hwndTree, code);
    int index;

    if (code == SFTTREEN_BEGINDRAG || code == SFTTREEN_DRAGGING)
        Drag(hwndTree);
    LogNotification(hwndDlg, hwndTree, code, lpszRefusal);

    switch (code) {
    case SFTTREEN_LBUTTONDOWN_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_TEXT:
        index = SftTree_GetExpandCollapseIndex(hwndTree);
        if (lpszRefusal)
            break;
        if (SftTree_GetItemExpand(hwndTree, index))
            SftTree_Collapse(hwndTree, index, TRUE);
        else
            SftTree_Expand(hwndTree, index, TRUE, GetKeyState(VK_CONTROL) < 0);
        break;
    case SFTTREEN_EXPANDALL:
        if (!lpszRefusal)
            SftTree_Expand(hwndTree, SftTree_GetExpandCollapseIndex(hwndTree), TRUE, TRUE);
        break;
    case SFTTREEN_AUTOEXPANDING:
        SftTree_Expand(hwndTree, SftTree_GetExpandCollapseIndex(hwndTree), TRUE, FALSE);
        break;

    case SFTTREEN_LBUTTONDOWN_CELLBMP:
    case SFTTREEN_LBUTTONDBLCLK_CELLBMP:
        ToggleShared(hwndTree, SftTree_GetCaretIndex(hwndTree));
        break;
    case SFTTREEN_LBUTTONDOWN_COLUMN_HEADER:
    case SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER:
        SftTree_SetHeaderButton(hwndTree, -1);
        break;
    case SFTTREEN_LBUTTONDBLCLK_COLUMNRES:
        SftTree_MakeColumnOptimal(hwndTree, SftTree_GetResizeColumn(hwndTree));
        SftTree_RecalcHorizontalExtent(hwndTree);
        break;

    case SFTTREEN_LBUTTONDOWN_TEXTAGAIN: {
        int col;
        if (SftTree_GetClickAgainPos(hwndTree, &index, &col) && col == COL_NAME)
            StartEdit(hwndTree, index);
        break;
     }
    case SFTTREEN_VALIDATEEDIT:
        EndEdit(hwndTree, TRUE);
        break;
    case SFTTREEN_QUITEDIT:
        EndEdit(hwndTree, FALSE);
        break;
    case SFTTREEN_KEYINTERCEPTED: {
        TCHAR vk;
        BYTE mask;
        SftTree_GetKeyHandling(hwndTree, NULL, &vk, &mask);
        EndEdit(hwndTree, vk == VK_RETURN);
        break;
     }

    case SFTTREEN_ENDDRAG: {
        LPSFTTREE_DRAGINFO lpInfo = SftTree_GetDragInfo(hwndTree);
        int folder = lpInfo->fDropOK ? DropFolder(hwndTree, lpInfo) : -1;
        EndDrag(hwndTree);
        if (folder >= 0)
            MoveToFolder(hwndTree, SftTree_GetCaretIndex(hwndTree), folder);
        break;
     }
    case SFTTREEN_CANCELDRAG:
        EndDrag(hwndTree);
        break;

    case SFTTREEN_DPI_CHANGED:
        SetItemIcons(hwndTree);
        SftTree_MakeRowHeaderOptimal(hwndTree);
        break;
    }
}

// F2 edits the name of the current item, the Space key changes its check box.
static int OnTreeKey(HWND hwndDlg, HWND hwndTree, int vk)
{
    TCHAR szData[100];
    int index = SftTree_GetCaretIndex(hwndTree);

    wsprintf(szData, TEXT("wVkey=0x%02X nCaretPos=%d"), vk, index);
    AddEvent(hwndDlg, TEXT("WM_VKEYTOITEM"), szData);
    switch (vk) {
    case VK_F2:
        StartEdit(hwndTree, index);
        return -2;                      // handled
    case VK_SPACE:
        ToggleShared(hwndTree, index);
        return -2;
    }
    return -1;                          // default action
}

/**********************************************************************/
/*                          Initialization                            */
/**********************************************************************/

static void InitTree(HWND hwndDlg)
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 180, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Name") },
        { 90, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Modified") },
        { 70, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Size") },
        { 60, ES_CENTER, ES_CENTER | SFTTREE_HEADER_UP, TEXT("Shared") },
    };
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    SFTTREE_CONTROL control;
    int i;

    SftTree_SetPixelScaling(hwndTree, SFTTREE_PIXELSCALING_STRETCH);
    SftTree_SetAccessibleName(hwndTree, TEXT("Documents"));
    SftTree_SetColumns(hwndTree, COLUMNS, columns);
    for (i = 0; i < COLUMNS; ++i)
        SftTree_SetHeaderCol(hwndTree, i, columns[i].lpszTitle);
    SftTree_SetShowHeader(hwndTree, TRUE);
    SftTree_SetShowHeaderButtons(hwndTree, TRUE);
    SftTree_SetReorderColumns(hwndTree, TRUE);
    SftTree_SetOpenEnded(hwndTree, FALSE);
    SftTree_SetTreeLineStyle(hwndTree, SFTTREE_TREELINE_AUTOMATIC0);
    SftTree_SetButtons(hwndTree, SFTTREE_BUTTON_AUTOMATIC3);
    SftTree_SetShowButtons(hwndTree, TRUE);
    SftTree_SetShowButton0(hwndTree, TRUE);
    SftTree_SetShowRowHeader(hwndTree, SFTTREE_ROWSTYLE_BUTTONCOUNT1);
    SftTree_SetShowGrid(hwndTree, TRUE);
    SftTree_SetGridStyle(hwndTree, SFTTREE_GRID_HORZ);
    SftTree_SetShowTruncated(hwndTree, TRUE);
    SftTree_SetSelectionStyle(hwndTree, SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE);
    SftTree_SetSelectionArea(hwndTree, SFTTREE_SELECTIONAREA_ALL);
    SftTree_SetUpdateCaretExpandCollapse(hwndTree, FALSE);
    SftTree_SetDragType(hwndTree, SFTTREE_DRAG_PIXELIMM);
    SftTree_SetDragBitmaps(hwndTree, TRUE);
    SftTree_SetDropHighlightStyle(hwndTree, SFTTREE_DROPHIGHLIGHT_ONTOP);
    SftTree_SetDarkMode(hwndTree, SFTTREE_DARKMODE_AUTO);
    SftTree_SetHighContrastMode(hwndTree, SFTTREE_HIGHCONTRAST_AUTO);
    control.cbSize = sizeof(control);
    SftTree_GetControlInfo(hwndTree, &control);
    control.iFlybyStyle = SFTTREE_FLYBY_ALLCOLUMNS;
    SftTree_SetControlInfo(hwndTree, &control);

    for (i = 0; i < ITEMS; ++i) {
        int index = SftTree_AddString(hwndTree, g_items[i].lpszName);
        SftTree_SetItemLevel(hwndTree, index, g_items[i].level);
        SftTree_SetTextCol(hwndTree, index, COL_MODIFIED, g_items[i].lpszModified);
        SftTree_SetTextCol(hwndTree, index, COL_SIZE, g_items[i].lpszSize);
        SftTree_SetItemData(hwndTree, index, (SFTTREE_DWORD_PTR) g_items[i].kind);
        if (g_items[i].kind == KIND_FILE) {
            SFTTREE_CELLINFOPARM info;
            info.index = index;
            info.iCol = COL_SHARED;
            SftTree_GetCellInfo(hwndTree, &info);
            Sft_SetPictureCheckBox(&info.Cell.CellPicture1, g_items[i].fShared, 14, 14, TRUE);
            info.Cell.flag = SFTTREE_BMP_LEFT;
            SftTree_SetCellInfo(hwndTree, &info);
        }
    }
    SetItemIcons(hwndTree);
    for (i = 0; i < SftTree_GetCount(hwndTree); ++i)
        if (GetKind(hwndTree, i) == KIND_LOCKED)
            SftTree_Collapse(hwndTree, i, TRUE);
    SftTree_MakeRowHeaderOptimal(hwndTree);
    SftTree_RecalcHorizontalExtent(hwndTree);
    SftTree_SetCurSel(hwndTree, 0);
}

// The list view's dark header keeps its dark text, so the text color is set when the header is drawn.
static LRESULT CALLBACK ListViewProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data)
{
    if (msg == WM_NOTIFY && ((LPNMHDR) lParam)->code == NM_CUSTOMDRAW && SftDarkMode_IsActive()) {
        LPNMCUSTOMDRAW lpDraw = (LPNMCUSTOMDRAW) lParam;
        if (lpDraw->dwDrawStage == CDDS_PREPAINT)
            return CDRF_NOTIFYITEMDRAW;
        if (lpDraw->dwDrawStage == CDDS_ITEMPREPAINT) {
            SetTextColor(lpDraw->hdc, SFTDARKMODE_TEXT_COLOR);
            return CDRF_DODEFAULT;
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void InitEventList(HWND hwndDlg)
{
    HWND hwndList = GetDlgItem(hwndDlg, IDC_EVENTS);
    LVCOLUMN col;

    SetWindowSubclass(hwndList, ListViewProc, 0, 0);
    ListView_SetExtendedListViewStyle(hwndList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    memset(&col, 0, sizeof(col));
    col.mask = LVCF_TEXT;
    col.pszText = (LPTSTR) TEXT("Event");
    ListView_InsertColumn(hwndList, 0, &col);
    col.pszText = (LPTSTR) TEXT("Event Data");
    ListView_InsertColumn(hwndList, 1, &col);
}

static void ApplyListColors(HWND hwndList)
{
    BOOL fDark = SftDarkMode_IsActive();
    COLORREF back = fDark ? SFTDARKMODE_BG_COLOR : GetSysColor(COLOR_WINDOW);
    COLORREF text = fDark ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_WINDOWTEXT);
    ListView_SetBkColor(hwndList, back);
    ListView_SetTextBkColor(hwndList, back);
    ListView_SetTextColor(hwndList, text);
    SetWindowTheme(ListView_GetHeader(hwndList), fDark ? L"DarkMode_ItemsView" : NULL, NULL);
    InvalidateRect(hwndList, NULL, TRUE);
}

/**********************************************************************/
/*                              Layout                                */
/**********************************************************************/

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const struct { int id, left, top, right, bottom; } g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 40 },
    { IDC_EVENTS, 0, 40, 100, 100 },
    { IDC_MOUSEMOVE, 100, 40, 100, 40 },
    { IDC_CLEAR, 100, 40, 100, 40 },
    { 0, 100, 0, 100, 0 },              // all others
};

static struct {
    int dpi;
    SIZE window, client;                // the dialog's initial size, which is also its smallest
    int count;
    struct { HWND hwnd; RECT rect; } controls[50];
} g_layout;

static int LayoutScale(HWND hwndDlg, int pixels)
{
    return MulDiv(pixels, SftTree_GetDPI(GetDlgItem(hwndDlg, IDC_TREE)), g_layout.dpi);
}

static void InitLayout(HWND hwndDlg)
{
    HWND hwndChild;
    RECT rect;

    g_layout.dpi = SftTree_GetDPI(GetDlgItem(hwndDlg, IDC_TREE));
    GetWindowRect(hwndDlg, &rect);
    g_layout.window.cx = rect.right - rect.left;
    g_layout.window.cy = rect.bottom - rect.top;
    GetClientRect(hwndDlg, &rect);
    g_layout.client.cx = rect.right;
    g_layout.client.cy = rect.bottom;
    for (hwndChild = GetWindow(hwndDlg, GW_CHILD); hwndChild && g_layout.count < 50; hwndChild = GetWindow(hwndChild, GW_HWNDNEXT)) {
        GetWindowRect(hwndChild, &rect);
        MapWindowPoints(HWND_DESKTOP, hwndDlg, (LPPOINT) &rect, 2);
        g_layout.controls[g_layout.count].hwnd = hwndChild;
        g_layout.controls[g_layout.count].rect = rect;
        ++g_layout.count;
    }
}

static void Layout(HWND hwndDlg)
{
    RECT client;
    int dx, dy, i, a;

    GetClientRect(hwndDlg, &client);
    if (g_layout.count == 0 || IsIconic(hwndDlg))
        return;
    dx = max(0, client.right - LayoutScale(hwndDlg, g_layout.client.cx));
    dy = max(0, client.bottom - LayoutScale(hwndDlg, g_layout.client.cy));

    for (i = 0; i < g_layout.count; ++i) {
        RECT rect = g_layout.controls[i].rect;
        for (a = 0; g_anchors[a].id && g_anchors[a].id != GetDlgCtrlID(g_layout.controls[i].hwnd); ++a)
            ;
        rect.left = LayoutScale(hwndDlg, rect.left) + dx * g_anchors[a].left / 100;
        rect.top = LayoutScale(hwndDlg, rect.top) + dy * g_anchors[a].top / 100;
        rect.right = LayoutScale(hwndDlg, rect.right) + dx * g_anchors[a].right / 100;
        rect.bottom = LayoutScale(hwndDlg, rect.bottom) + dy * g_anchors[a].bottom / 100;
        SetWindowPos(g_layout.controls[i].hwnd, NULL, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    RedrawWindow(hwndDlg, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static void CenterWindow(HWND hwnd)
{
    MONITORINFO mi = { sizeof(mi) };
    RECT rc;

    GetWindowRect(hwnd, &rc);
    GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    SetWindowPos(hwnd, NULL, (mi.rcWork.left + mi.rcWork.right - (rc.right - rc.left)) / 2,
        (mi.rcWork.top + mi.rcWork.bottom - (rc.bottom - rc.top)) / 2, 0, 0, SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
}

static void SizeListColumns(HWND hwndDlg)
{
    HWND hwndList = GetDlgItem(hwndDlg, IDC_EVENTS);
    RECT rect;
    GetClientRect(hwndList, &rect);
    ListView_SetColumnWidth(hwndList, 0, rect.right * 48 / 100);
    ListView_SetColumnWidth(hwndList, 1, LVSCW_AUTOSIZE_USEHEADER);
}

/**********************************************************************/
/*                           Dialog Proc                              */
/**********************************************************************/

INT_PTR CALLBACK MainDialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        SendMessage(hwndDlg, WM_SETICON, ICON_BIG, (LPARAM) LoadIcon(g_hInst, MAKEINTRESOURCE(IDI_APP)));
        InitEventList(hwndDlg);
        InitTree(hwndDlg);
        SetDlgItemText(hwndDlg, IDC_HELPTEXT,
            TEXT("The tree control sends its notifications to its parent window, which lists them below with the data it can ask for.\n\n")
            TEXT("- Expand folders. The locked folder stays closed.\n")
            TEXT("- Drag files and folders into another folder.\n")
            TEXT("- Press F2, or click the name of the selected item again, to change it. The characters \\ / : * ? are refused.\n")
            TEXT("- Click a check box or press Space to share a file.\n")
            TEXT("- Use the column headers and the other mouse buttons."));
        SftDarkMode_ApplyToDialog(hwndDlg);
        ApplyListColors(GetDlgItem(hwndDlg, IDC_EVENTS));
        InitLayout(hwndDlg);
        SizeListColumns(hwndDlg);
        CenterWindow(hwndDlg);
        ClearEvents(hwndDlg);
        return TRUE;

    case WM_SIZE:
    case WM_APP_LAYOUT:
        Layout(hwndDlg);
        SizeListColumns(hwndDlg);
        return TRUE;
    case WM_DPICHANGED:
        PostMessage(hwndDlg, WM_APP_LAYOUT, 0, 0);  // after Windows has moved the controls
        break;

    case WM_GETMINMAXINFO: {
        LPMINMAXINFO lpInfo = (LPMINMAXINFO) lParam;
        if (g_layout.count > 0) {
            lpInfo->ptMinTrackSize.x = LayoutScale(hwndDlg, g_layout.window.cx);
            lpInfo->ptMinTrackSize.y = LayoutScale(hwndDlg, g_layout.window.cy);
        }
        return TRUE;
     }

    case WM_SETTINGCHANGE: {
        INT_PTR dmResult;
        BOOL fHandled = SftDarkMode_HandleDialogMessage(hwndDlg, msg, wParam, lParam, &dmResult);
        ApplyListColors(GetDlgItem(hwndDlg, IDC_EVENTS));
        if (fHandled)
            return dmResult;
        return FALSE;
     }

    case WM_VKEYTOITEM:
        return OnTreeKey(hwndDlg, (HWND) lParam, LOWORD(wParam));

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_TREE:
            OnTreeNotify(hwndDlg, (HWND) lParam, HIWORD(wParam));
            return TRUE;
        case IDC_CLEAR:
            ClearEvents(hwndDlg);
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
        break;

    case WM_DESTROY: {
        int i;
        for (i = 0; i < KINDS; ++i)
            DestroyIcon(g_hIcons[i]);
        break;
     }
    }

    {
        INT_PTR dmResult;
        if (SftDarkMode_HandleDialogMessage(hwndDlg, msg, wParam, lParam, &dmResult))
            return dmResult;
    }

    return FALSE;
}

/**********************************************************************/
/*                              WinMain                               */
/**********************************************************************/

int PASCAL WinMain(HINSTANCE hinst, HINSTANCE hinstPrev, LPSTR lpszCmdLine, int cmdShow)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES };

    g_hInst = hinst;

    InitCommonControlsEx(&icc);
    SftDarkMode_Init();                 /* Dark mode support */
    SftTree_RegisterApp(hinst);         /* Register with SftTree/DLL */

    DialogBox(g_hInst, MAKEINTRESOURCE(IDD_MAIN), NULL, MainDialogProc);

    SftTree_UnregisterApp(hinst);       /* Unregister from SftTree/DLL */

    return 0;
}
