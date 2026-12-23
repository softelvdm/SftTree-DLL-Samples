/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/
/* SftTree/DLL 8.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftTree-DLL-8.0-reference.txt - see AGENTS.md. */

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
#include <oleauto.h>
#include <stdlib.h>
#include <uxtheme.h>
#include <vssym32.h>
#pragma comment(lib, "uxtheme.lib")

#include "SftTree.h"                    /* SftTree/DLL Header File */

#define SFTDARKMODE_IMPLEMENTATION
#include "SftDarkMode.h"                /* Dark mode support */

#include "resource.h"                   // application resources

#define WM_APP_LAYOUT   (WM_APP + 1)

HINSTANCE g_hInst;                      // App Instance Handle

/**********************************************************************/
/*                               Data                                 */
/**********************************************************************/

enum { COL_TASK, COL_OWNER, COL_START, COL_DAYS, COL_FINISH, COL_TIMELINE, COLUMNS };

#define MAXDAYS     999                 // longest task

// The name of a task is the text of its item, everything else is here. The tree control's items point to their tasks.
typedef struct tagTask {
    int owner;                          // index in g_owners
    int start;                          // date, in days since December 30, 1899
    int days;                           // parent items get start and days from their subtasks
} TASK, * LPTASK;

static const struct {
    LPCTSTR lpszName;
    COLORREF color;
} g_owners[] = {
    { TEXT("Anna Berg"), RGB(40, 130, 220) },
    { TEXT("Joan Keller"), RGB(150, 90, 200) },
    { TEXT("Li Wei"), RGB(30, 150, 140) },
    { TEXT("Marco Silva"), RGB(220, 120, 30) },
    { TEXT("Priya Nair"), RGB(205, 70, 120) },
};
#define OWNERS  ((int) (sizeof(g_owners) / sizeof(g_owners[0])))

static const struct {
    int level;
    LPCTSTR lpszName;
    int owner;
    int start, days;                    // start in days from today
} g_plan[] = {
    { 0, TEXT("Contoso Website"), 0 },
    { 1, TEXT("Planning"), 0 },
    { 2, TEXT("Collect requirements"), 0, -21, 8 },
    { 2, TEXT("Interview customers"), 3, -17, 7 },
    { 2, TEXT("Approve budget"), 1, -10, 3 },
    { 1, TEXT("Design"), 4 },
    { 2, TEXT("Page layouts"), 4, -8, 10 },
    { 2, TEXT("Icons and photos"), 4, 1, 8 },
    { 2, TEXT("Accessibility review"), 2, 7, 5 },
    { 1, TEXT("Development"), 3 },
    { 2, TEXT("Product catalog"), 3, 2, 14 },
    { 2, TEXT("Shopping cart"), 2, 10, 12 },
    { 2, TEXT("Payment service"), 2, 20, 9 },
    { 1, TEXT("Launch"), 1 },
    { 2, TEXT("Load test"), 3, 29, 4 },
    { 2, TEXT("Announcement"), 1, 31, 3 },
    { 2, TEXT("Go live"), 0, 34, 1 },
    { 0, TEXT("Office Move"), 1 },
    { 1, TEXT("Compare quotes"), 1, -6, 5 },
    { 1, TEXT("Sign contract"), 1, 3, 2 },
    { 1, TEXT("Pack and move"), 0, 15, 6 },
};
#define PLANITEMS   ((int) (sizeof(g_plan) / sizeof(g_plan[0])))

static LPTASK GetTask(HWND hwndTree, int index)
{
    return (LPTASK) SftTree_GetItemData(hwndTree, index);
}

static int FindTask(HWND hwndTree, LPTASK lpTask)
{
    int index;
    for (index = SftTree_GetCount(hwndTree) - 1; index >= 0 && GetTask(hwndTree, index) != lpTask; --index)
        ;
    return index;
}

static LPTASK NewTask(int owner, int start, int days)
{
    LPTASK lpTask = (LPTASK) malloc(sizeof(TASK));
    if (lpTask) {
        lpTask->owner = owner;
        lpTask->start = start;
        lpTask->days = days;
    }
    return lpTask;
}

// The tree control calls this for every item that is deleted.
static void CALLBACK DeleteTask(HWND hwndTree, int index, SFTTREE_DWORD_PTR itemData, SFTTREE_DWORD_PTR userData)
{
    free((LPTASK) itemData);
}

static int Today(void)
{
    SYSTEMTIME st;
    double date;
    GetLocalTime(&st);
    SystemTimeToVariantTime(&st, &date);
    return (int) date;
}

static void FormatDay(int day, LPCTSTR lpszFormat, LPTSTR lpszText, int cchMax)
{
    SYSTEMTIME st;
    if (!VariantTimeToSystemTime(day, &st) || !GetDateFormat(LOCALE_USER_DEFAULT, lpszFormat ? 0 : DATE_SHORTDATE, &st, lpszFormat, lpszText, cchMax))
        lpszText[0] = 0;
}

static BOOL IsParentItem(HWND hwndTree, int index)
{
    return SftTree_GetDependentCount(hwndTree, index, FALSE) > 0;
}

// Returns the last item of a branch, which is the item itself or its last dependent.
static int LastOfBranch(HWND hwndTree, int index)
{
    return index + SftTree_GetDependentCount(hwndTree, index, TRUE);
}

/**********************************************************************/
/*                       Pictures and Fonts                           */
/**********************************************************************/

static HICON g_hIcons[3];               // expandable, expanded and leaf items
static HFONT g_hBoldFont;               // parent items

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

static int Scale(HWND hwndTree, int pixels)
{
    return MulDiv(pixels, SftTree_GetDPI(hwndTree), 96);
}

static void FreeResources(HICON hIcons[3], HFONT hBoldFont)
{
    int i;
    for (i = 0; i < 3; ++i)
        if (hIcons[i])
            DestroyIcon(hIcons[i]);
    if (hBoldFont)
        DeleteObject(hBoldFont);
}

// Loads the pictures and the bold font for the monitor that shows the tree control.
static void LoadResources(HWND hwndTree)
{
    static const SHSTOCKICONID ids[3] = { SIID_FOLDER, SIID_FOLDEROPEN, SIID_DOCNOASSOC };
    SFTTREE_CELLINFOPARM info;
    SFT_PICTURE pictures[3];
    LOGFONT lf;
    int size, i;

    for (i = 0; i < 3; ++i) {
        g_hIcons[i] = LoadStockIcon(ids[i], Scale(hwndTree, 16));
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureIcon(&pictures[i], g_hIcons[i]);
    }
    SftTree_SetPictures(hwndTree, pictures);

    // the size of cell pictures is registered before they are used
    memset(&info, 0, sizeof(info));
    info.index = -1;
    size = Scale(hwndTree, 9);
    Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, 0, 0);
    SftTree_SetCellInfo(hwndTree, &info);

    GetObject((HFONT) SendMessage(hwndTree, WM_GETFONT, 0, 0), sizeof(lf), &lf);
    lf.lfWeight = FW_BOLD;
    g_hBoldFont = CreateFontIndirect(&lf);
}

/**********************************************************************/
/*                               Plan                                 */
/**********************************************************************/

static int g_firstDay, g_lastDay;       // shown by the timeline

static void ShowTask(HWND hwndTree, int index)
{
    LPTASK lpTask = GetTask(hwndTree, index);
    BOOL fParent = IsParentItem(hwndTree, index);
    int size = Scale(hwndTree, 9);
    TCHAR szText[80];
    int col;

    SftTree_SetTextCol(hwndTree, index, COL_OWNER, g_owners[lpTask->owner].lpszName);
    FormatDay(lpTask->start, NULL, szText, 80);
    SftTree_SetTextCol(hwndTree, index, COL_START, szText);
    wsprintf(szText, TEXT("%d"), lpTask->days);
    SftTree_SetTextCol(hwndTree, index, COL_DAYS, szText);
    FormatDay(lpTask->start + lpTask->days - 1, NULL, szText, 80);
    SftTree_SetTextCol(hwndTree, index, COL_FINISH, szText);

    for (col = 0; col < COLUMNS; ++col) {
        SFTTREE_CELLINFOPARM info;
        BOOL fCalculated = col >= COL_FINISH || (fParent && col >= COL_START);
        memset(&info, 0, sizeof(info));
        info.index = index;
        info.iCol = col;
        SftTree_GetCellInfo(hwndTree, &info);
        info.Cell.hFont = fParent ? g_hBoldFont : NULL;
        // the tree control only stores this flag, it is used by StartEdit
        info.Cell.flag2 = fCalculated ? SFTTREECELL_EDITIGNORE : 0;
        if (col == COL_OWNER)
            Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, g_owners[lpTask->owner].color, g_owners[lpTask->owner].color);
        SftTree_SetCellInfo(hwndTree, &info);
    }
}

// Calculates the parent items from their subtasks, from the last item to the first, so children come before their parents.
static void UpdatePlan(HWND hwndTree)
{
    int index;

    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    g_firstDay = INT_MAX;
    g_lastDay = INT_MIN;
    for (index = SftTree_GetCount(hwndTree) - 1; index >= 0; --index) {
        LPTASK lpTask = GetTask(hwndTree, index);
        int child = SftTree_GetDependent(hwndTree, index, SFTTREE_DEPENDENT_FIRST);
        if (child >= 0) {
            int start = INT_MAX, end = INT_MIN;
            for ( ; child >= 0; child = SftTree_GetSibling(hwndTree, child, SFTTREE_SIBLING_NEXT)) {
                LPTASK lpChild = GetTask(hwndTree, child);
                start = min(start, lpChild->start);
                end = max(end, lpChild->start + lpChild->days);
            }
            lpTask->start = start;
            lpTask->days = end - start;
        }
        g_firstDay = min(g_firstDay, lpTask->start - 2);
        g_lastDay = max(g_lastDay, lpTask->start + lpTask->days + 1);
        ShowTask(hwndTree, index);
    }
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hwndTree, NULL, TRUE);
}

// Moves a branch in front of the item "to" and gives it another level. Returns its new index.
static int MoveBranch(HWND hwndTree, int from, int to, int level)
{
    int count = LastOfBranch(hwndTree, from) - from + 1;
    int levels = level - SftTree_GetItemLevel(hwndTree, from);
    BOOL fExpanded = SftTree_GetItemExpand(hwndTree, from);
    int i;

    if (to >= from && to <= from + count)
        to = from;                      // stays where it is
    else {
        SftTree_MoveItems(hwndTree, from, count, to);   // expands the items it moves
        if (to > from)
            to -= count;
    }
    for (i = to; i < to + count; ++i)
        SftTree_SetItemLevel(hwndTree, i, SftTree_GetItemLevel(hwndTree, i) + levels);
    if (count > 1 && !fExpanded)
        SftTree_Collapse(hwndTree, to, TRUE);
    return to;
}

static void SelectOnly(HWND hwndTree, int index)
{
    SftTree_SelItemRange(hwndTree, FALSE, 0, SftTree_GetCount(hwndTree) - 1);
    if (index >= 0) {
        SftTree_SetSel(hwndTree, index, TRUE);
        SftTree_SetCaretIndex(hwndTree, index);
        SftTree_MakeRowVisible(hwndTree, index);
    }
}

// Returns the selected tasks without those whose parent item is selected too, because they go where the parent goes.
static int GetSelectedBranches(HWND hwndTree, LPTASK** lplpTasks)
{
    int count = SftTree_GetCount(hwndTree), tasks = 0, index;
    LPTASK* lpTasks = (LPTASK*) malloc((count + 1) * sizeof(LPTASK));

    *lplpTasks = lpTasks;
    if (!lpTasks)
        return 0;
    for (index = 0; index < count; ++index)
        if (SftTree_GetSel(hwndTree, index) > 0) {
            lpTasks[tasks++] = GetTask(hwndTree, index);
            index = LastOfBranch(hwndTree, index);
        }
    return tasks;
}

/**********************************************************************/
/*                             Editing                                */
/**********************************************************************/

static HWND g_hwndEdit;                 // edit control or combo box while a cell is edited
static int g_editIndex, g_editCol;

static BOOL IsEditable(HWND hwndTree, int index, int col)
{
    SFTTREE_CELLINFOPARM info;

    if (SftTree_GetItemEditIgnore(hwndTree, index))
        return FALSE;
    info.index = index;
    info.iCol = col;
    SftTree_GetCellInfo(hwndTree, &info);
    return (info.Cell.flag2 & SFTTREECELL_EDITIGNORE) == 0;
}

static void StartEdit(HWND hwndTree, int index, int col)
{
    HFONT hFont = (HFONT) SendMessage(hwndTree, WM_GETFONT, 0, 0);
    HWND hwndParent;
    RECT rect;
    TCHAR szText[200];
    BYTE keys[256];
    TEXTMETRIC tm;
    HDC hDC;
    int height;

    if (!IsEditable(hwndTree, index, col))
        return;
    SelectOnly(hwndTree, index);
    SftTree_MakeCellVisible(hwndTree, index, col);
    if (!SftTree_GetDisplayCellRect(hwndTree, index, col, TRUE, &rect, NULL))
        return;
    SftTree_AdjustCellEditRect(hwndTree, index, col, &rect);
    SftTree_GetTextCol(hwndTree, index, col, szText);

    // the height fits the font, which can be higher than the cell
    hDC = GetDC(hwndTree);
    hFont = (HFONT) SelectObject(hDC, hFont);
    GetTextMetrics(hDC, &tm);
    hFont = (HFONT) SelectObject(hDC, hFont);
    ReleaseDC(hwndTree, hDC);
    height = max(rect.bottom - rect.top, tm.tmHeight + Scale(hwndTree, col == COL_OWNER ? 8 : 5));
    rect.top -= (height - (rect.bottom - rect.top)) / 2;

    hwndParent = SftTree_GetCellEditWindow(hwndTree, index, col);
    if (col == COL_OWNER) {
        int i;
        g_hwndEdit = CreateWindow(TEXT("COMBOBOX"), NULL, WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST, rect.left, rect.top,
            rect.right - rect.left, height * 8, hwndParent, (HMENU) IDC_EDIT, g_hInst, NULL);
        if (!g_hwndEdit)
            return;
        SendMessage(g_hwndEdit, WM_SETFONT, (WPARAM) hFont, 0);
        SendMessage(g_hwndEdit, CB_SETITEMHEIGHT, (WPARAM) -1, height - Scale(hwndTree, 6));
        for (i = 0; i < OWNERS; ++i)
            ComboBox_AddString(g_hwndEdit, g_owners[i].lpszName);
        ComboBox_SetCurSel(g_hwndEdit, GetTask(hwndTree, index)->owner);
        SftDarkMode_ApplyToComboBox(g_hwndEdit);
    } else {
        g_hwndEdit = CreateWindow(TEXT("EDIT"), szText, WS_CHILD | WS_BORDER | ES_AUTOHSCROLL | (col == COL_DAYS ? ES_RIGHT | ES_NUMBER : 0),
            rect.left, rect.top, rect.right - rect.left, height, hwndParent, (HMENU) IDC_EDIT, g_hInst, NULL);
        if (!g_hwndEdit)
            return;
        SendMessage(g_hwndEdit, WM_SETFONT, (WPARAM) hFont, 0);
        Edit_LimitText(g_hwndEdit, 100);
        Edit_SetSel(g_hwndEdit, 0, -1);
        SftDarkMode_ApplyToControl(g_hwndEdit);
    }
    g_editIndex = index;
    g_editCol = col;
    ShowWindow(g_hwndEdit, SW_SHOW);
    SetFocus(g_hwndEdit);

    // The tree control sends SFTTREEN_KEYINTERCEPTED for these keys
    memset(keys, 0, sizeof(keys));
    keys[VK_TAB] = SFTTREE_HANDLEPURE | SFTTREE_HANDLESHIFT;
    keys[VK_RETURN] = keys[VK_ESCAPE] = SFTTREE_HANDLEPURE;
    if (col != COL_OWNER)
        keys[VK_UP] = keys[VK_DOWN] = SFTTREE_HANDLEPURE;
    SftTree_SetKeyHandling(hwndTree, keys);
}

static void QuitEdit(HWND hwndTree)
{
    HWND hwndEdit = g_hwndEdit;
    BOOL fFocus = hwndEdit && GetFocus() == hwndEdit;

    g_hwndEdit = NULL;
    if (hwndEdit)
        DestroyWindow(hwndEdit);
    if (fFocus)
        SetFocus(hwndTree);
}

// Saves what was entered. Returns FALSE if it isn't valid, then editing continues.
static BOOL SaveEdit(HWND hwndTree)
{
    LPTASK lpTask;
    LPCWSTR lpszError = NULL;
    TCHAR szText[200];
    WCHAR szDate[200];
    double date;
    int days;

    if (!g_hwndEdit)
        return TRUE;
    lpTask = GetTask(hwndTree, g_editIndex);
    GetWindowText(g_hwndEdit, szText, 200);
    switch (g_editCol) {
    case COL_TASK:
        if (szText[0])
            SftTree_SetTextCol(hwndTree, g_editIndex, COL_TASK, szText);
        else
            lpszError = L"Enter a name for the task.";
        break;
    case COL_OWNER:
        lpTask->owner = max(0, ComboBox_GetCurSel(g_hwndEdit));
        break;
    case COL_START:
        GetWindowTextW(g_hwndEdit, szDate, 200);
        if (SUCCEEDED(VarDateFromStr(szDate, LOCALE_USER_DEFAULT, VAR_DATEVALUEONLY, &date)) && date >= 1)
            lpTask->start = (int) date;
        else
            lpszError = L"Enter a date.";
        break;
    case COL_DAYS:
        days = GetDlgItemInt(GetParent(g_hwndEdit), IDC_EDIT, NULL, FALSE);
        if (days >= 1 && days <= MAXDAYS)
            lpTask->days = days;
        else
            lpszError = L"Enter a number of days from 1 to 999.";
        break;
    }
    if (lpszError) {
        EDITBALLOONTIP tip = { sizeof(tip), L"Not valid", lpszError, TTI_WARNING };
        SetFocus(g_hwndEdit);
        Edit_SetSel(g_hwndEdit, 0, -1);
        Edit_ShowBalloonTip(g_hwndEdit, &tip);
        return FALSE;
    }
    QuitEdit(hwndTree);
    UpdatePlan(hwndTree);
    return TRUE;
}

// Edits the next or previous cell that can be edited, in the order the columns are displayed.
static void EditNextCell(HWND hwndTree, int step)
{
    int index = g_editIndex;
    int first = SftTree_GetFirstDisplayColumn(hwndTree), last = SftTree_GetLastDisplayColumn(hwndTree);
    int col = SftTree_GetDisplayColumn(hwndTree, g_editCol);

    while (index >= 0) {
        col += step;
        if (col < first || col > last) {
            col = step > 0 ? first : last;
            index = step > 0 ? SftTree_GetNextShown(hwndTree, index) : index > 0 ? SftTree_GetPrevShown(hwndTree, index) : -1;
        }
        if (index >= 0 && IsEditable(hwndTree, index, SftTree_GetRealColumn(hwndTree, col))) {
            StartEdit(hwndTree, index, SftTree_GetRealColumn(hwndTree, col));
            return;
        }
    }
}

// Edits the same column of the next or previous item where it can be edited.
static void EditNextRow(HWND hwndTree, int step)
{
    int index = g_editIndex;

    do {
        index = step > 0 ? SftTree_GetNextShown(hwndTree, index) : index > 0 ? SftTree_GetPrevShown(hwndTree, index) : -1;
    } while (index >= 0 && !IsEditable(hwndTree, index, g_editCol));
    StartEdit(hwndTree, index >= 0 ? index : g_editIndex, g_editCol);
}

static void OnEditKey(HWND hwndTree)
{
    TCHAR vk;
    BYTE mask;

    SftTree_GetKeyHandling(hwndTree, NULL, &vk, &mask);
    if (vk == VK_ESCAPE)
        QuitEdit(hwndTree);
    else if (SaveEdit(hwndTree)) {
        if (vk == VK_TAB)
            EditNextCell(hwndTree, (mask & SFTTREE_HANDLESHIFT) ? -1 : 1);
        else if (vk == VK_UP || vk == VK_DOWN)
            EditNextRow(hwndTree, vk == VK_DOWN ? 1 : -1);
    }
}

/**********************************************************************/
/*                             Commands                               */
/**********************************************************************/

static void InsertTask(HWND hwndTree, int current, BOOL fSubtask)
{
    LPTASK lpTask = current >= 0 ? NewTask(GetTask(hwndTree, current)->owner, GetTask(hwndTree, current)->start, 1) : NewTask(0, Today(), 1);
    int level = current >= 0 ? SftTree_GetItemLevel(hwndTree, current) : 0;
    int index;

    if (!lpTask)
        return;
    if (current >= 0)
        SftTree_Expand(hwndTree, current, TRUE, FALSE);
    index = SftTree_InsertString(hwndTree, current >= 0 ? LastOfBranch(hwndTree, current) + 1 : -1, TEXT("New task"));
    SftTree_SetItemData(hwndTree, index, (SFTTREE_DWORD_PTR) lpTask);
    SftTree_SetItemLevel(hwndTree, index, fSubtask && current >= 0 ? level + 1 : level);
    UpdatePlan(hwndTree);
    StartEdit(hwndTree, index, COL_TASK);
}

static void DuplicateBranch(HWND hwndTree, int index)
{
    int count, i;

    SftTree_Expand(hwndTree, index, TRUE, TRUE);
    count = LastOfBranch(hwndTree, index) - index + 1;
    SftTree_CopyItems(hwndTree, index, count, index + count);
    for (i = index + count; i < index + 2 * count; ++i) {
        // the copied item still points to the original's task
        LPTASK lpTask = GetTask(hwndTree, i - count);
        SftTree_SetItemData(hwndTree, i, (SFTTREE_DWORD_PTR) NewTask(lpTask->owner, lpTask->start, lpTask->days));
    }
    UpdatePlan(hwndTree);
    SelectOnly(hwndTree, index + count);
}

static void DeleteSelection(HWND hwndTree)
{
    LPTASK* lpTasks;
    int count = GetSelectedBranches(hwndTree, &lpTasks), index = 0, i, last;

    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    for (i = 0; i < count; ++i) {
        index = FindTask(hwndTree, lpTasks[i]);
        for (last = LastOfBranch(hwndTree, index); last >= index; --last)
            SftTree_DeleteString(hwndTree, last);
    }
    free(lpTasks);
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    UpdatePlan(hwndTree);
    if (count > 0)
        SelectOnly(hwndTree, min(index, SftTree_GetCount(hwndTree) - 1));
}

// Where the current item goes with a command. Returns FALSE if it can't go there.
static BOOL GetMoveTarget(HWND hwndTree, int id, int index, LPINT lpTo, LPINT lpLevel)
{
    int previous = SftTree_GetSibling(hwndTree, index, SFTTREE_SIBLING_PREV);
    int next = SftTree_GetSibling(hwndTree, index, SFTTREE_SIBLING_NEXT);
    int parent = SftTree_GetParent(hwndTree, index);

    *lpLevel = SftTree_GetItemLevel(hwndTree, index);
    switch (id) {
    case ID_MOVEUP:
        *lpTo = previous;
        return previous >= 0;
    case ID_MOVEDOWN:
        *lpTo = next >= 0 ? LastOfBranch(hwndTree, next) + 1 : -1;
        return next >= 0;
    case ID_INDENT:                     // becomes the last subtask of the item before it
        *lpTo = index;
        ++*lpLevel;
        return previous >= 0;
    case ID_OUTDENT:                    // goes behind its parent item
        *lpTo = parent >= 0 ? LastOfBranch(hwndTree, parent) + 1 : -1;
        --*lpLevel;
        return parent >= 0;
    }
    return FALSE;
}

static void OnCommand(HWND hwndTree, int id)
{
    int index = SftTree_GetCaretIndex(hwndTree), to, level;

    if (SftTree_GetCount(hwndTree) == 0 && id != ID_NEWTASK)
        return;
    switch (id) {
    case ID_EDIT: StartEdit(hwndTree, index, COL_TASK); break;
    case ID_NEWTASK: InsertTask(hwndTree, SftTree_GetCount(hwndTree) > 0 ? index : -1, FALSE); break;
    case ID_NEWSUBTASK: InsertTask(hwndTree, index, TRUE); break;
    case ID_DUPLICATE: DuplicateBranch(hwndTree, index); break;
    case ID_DELETE: DeleteSelection(hwndTree); break;
    case ID_EXPANDALL:
    case ID_COLLAPSEALL:
        SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
        for (index = 0; index >= 0; index = SftTree_GetSibling(hwndTree, index, SFTTREE_SIBLING_NEXT))
            if (id == ID_EXPANDALL)
                SftTree_Expand(hwndTree, index, TRUE, TRUE);
            else
                SftTree_Collapse(hwndTree, index, TRUE);
        if (id == ID_COLLAPSEALL)
            SelectOnly(hwndTree, SftTree_GetCaretIndex(hwndTree));  // the selected items may be hidden now
        SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(hwndTree, NULL, TRUE);
        break;
    default:
        if (GetMoveTarget(hwndTree, id, index, &to, &level)) {
            if (id == ID_INDENT)
                SftTree_Expand(hwndTree, SftTree_GetSibling(hwndTree, index, SFTTREE_SIBLING_PREV), TRUE, FALSE);
            index = MoveBranch(hwndTree, index, to, level);
            UpdatePlan(hwndTree);
            SelectOnly(hwndTree, index);
        }
        break;
    }
}

// The menu opens at the mouse pointer, or below the current item when it was opened with the keyboard.
static void ShowContextMenu(HWND hwndDlg, HWND hwndTree, LPARAM lParam)
{
    static const int moves[] = { ID_MOVEUP, ID_MOVEDOWN, ID_INDENT, ID_OUTDENT };
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    HMENU hMenu = LoadMenu(g_hInst, MAKEINTRESOURCE(IDR_CONTEXT)), hPopup = GetSubMenu(hMenu, 0);
    int index = SftTree_GetCaretIndex(hwndTree), to, level, i;
    BOOL fItem;
    RECT rect;

    if (pt.x == -1 && pt.y == -1) {
        pt.x = pt.y = 0;
        SftTree_MakeRowVisible(hwndTree, index);
        if (SftTree_GetDisplayCellRect(hwndTree, index, COL_TASK, TRUE, &rect, NULL)) {
            pt.x = rect.left;
            pt.y = rect.bottom;
        }
        ClientToScreen(hwndTree, &pt);
    } else {
        POINT ptTree = pt;
        ScreenToClient(hwndTree, &ptTree);
        index = SftTree_CalcIndexFromPointEx(hwndTree, &ptTree);
        if (index >= 0 && index < SftTree_GetCount(hwndTree)) {
            if (SftTree_GetSel(hwndTree, index) > 0)
                SftTree_SetCaretIndex(hwndTree, index);
            else
                SelectOnly(hwndTree, index);
        }
        index = SftTree_GetCaretIndex(hwndTree);
    }

    fItem = SftTree_GetCount(hwndTree) > 0;
    for (i = ID_EDIT; i <= ID_COLLAPSEALL; ++i)
        EnableMenuItem(hPopup, i, fItem || i == ID_NEWTASK ? MF_ENABLED : MF_GRAYED);
    for (i = 0; fItem && i < 4; ++i)
        EnableMenuItem(hPopup, moves[i], GetMoveTarget(hwndTree, moves[i], index, &to, &level) ? MF_ENABLED : MF_GRAYED);
    TrackPopupMenu(hPopup, TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwndDlg, NULL);
    DestroyMenu(hMenu);
}

/**********************************************************************/
/*                          Drag and Drop                             */
/**********************************************************************/

typedef struct tagDropPlace {
    int item;                           // item below the mouse pointer
    BOOL fInto;                         // drop into this item, otherwise in front of it
} DROPPLACE, * LPDROPPLACE;

// The upper third of an item stands for the place in front of it, the rest for the item itself.
static BOOL GetDropPlace(HWND hwndTree, LPDROPPLACE lpPlace)
{
    LPSFTTREE_DRAGINFO lpInfo = SftTree_GetDragInfo(hwndTree);
    POINT pt = lpInfo->ptDrag;
    RECT rect;
    int index;

    if (lpInfo->hwnd != hwndTree)
        return FALSE;
    ScreenToClient(hwndTree, &pt);
    lpPlace->item = SftTree_CalcIndexFromPointEx(hwndTree, &pt);
    lpPlace->fInto = FALSE;
    if (lpPlace->item < 0)
        return FALSE;
    if (lpPlace->item >= SftTree_GetCount(hwndTree))
        return TRUE;                    // behind the last item
    if (SftTree_GetItemRect(hwndTree, lpPlace->item, &rect) == 0)
        lpPlace->fInto = pt.y >= rect.top + (rect.bottom - rect.top) / 3;

    // a task can't be moved into itself
    for (index = lpPlace->item; index >= 0; index = SftTree_GetParent(hwndTree, index))
        if (SftTree_GetSel(hwndTree, index) > 0)
            return FALSE;
    return TRUE;
}

static void OnDragging(HWND hwndTree)
{
    LPSFTTREE_DRAGINFO lpInfo = SftTree_GetDragInfo(hwndTree);
    DROPPLACE place;
    DWORD style;

    lpInfo->fDropOK = GetDropPlace(hwndTree, &place);
    if (!lpInfo->fDropOK) {
        SftTree_StopAutoExpandTimer(hwndTree);
        SftTree_SetDropHighlight(hwndTree, -1, FALSE);
        return;
    }
    style = place.fInto ? SFTTREE_DROPHIGHLIGHT_ONTOP : SFTTREE_DROPHIGHLIGHT_BETWEEN;
    if (place.item == SftTree_GetDropHighlight(hwndTree) && style == SftTree_GetDropHighlightStyle(hwndTree))
        return;
    SftTree_SetDropHighlight(hwndTree, -1, FALSE);
    SftTree_SetDropHighlightStyle(hwndTree, style);
    SftTree_SetDropHighlight(hwndTree, place.item, TRUE);
    if (place.fInto && IsParentItem(hwndTree, place.item) && !SftTree_GetItemExpand(hwndTree, place.item))
        SftTree_StartAutoExpandTimer(hwndTree, place.item, FALSE, 700);
    else
        SftTree_StopAutoExpandTimer(hwndTree);
}

static void OnEndDrag(HWND hwndTree, BOOL fDrop)
{
    DROPPLACE place;
    LPTASK* lpTasks;
    int count, i, to, level, index;

    fDrop = fDrop && GetDropPlace(hwndTree, &place);
    SftTree_StopAutoExpandTimer(hwndTree);
    SftTree_SetDropHighlight(hwndTree, -1, FALSE);
    if (!fDrop)
        return;

    if (place.item >= SftTree_GetCount(hwndTree)) {
        to = place.item;
        level = 0;
    } else {
        level = SftTree_GetItemLevel(hwndTree, place.item);
        to = place.item;
        if (place.fInto) {
            SftTree_Expand(hwndTree, place.item, TRUE, FALSE);
            to = LastOfBranch(hwndTree, place.item) + 1;
            ++level;
        }
    }
    count = GetSelectedBranches(hwndTree, &lpTasks);
    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    for (i = 0; i < count; ++i) {
        index = MoveBranch(hwndTree, FindTask(hwndTree, lpTasks[i]), to, level);
        to = LastOfBranch(hwndTree, index) + 1;
    }
    SftTree_SelItemRange(hwndTree, FALSE, 0, SftTree_GetCount(hwndTree) - 1);
    for (i = 0; i < count; ++i)
        SftTree_SetSel(hwndTree, FindTask(hwndTree, lpTasks[i]), TRUE);
    if (count > 0)
        SftTree_SetCaretIndex(hwndTree, FindTask(hwndTree, lpTasks[0]));
    free(lpTasks);
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    UpdatePlan(hwndTree);
}

/**********************************************************************/
/*                             Timeline                               */
/**********************************************************************/

static int DayToX(LPCRECT lpRect, int day)
{
    return lpRect->left + MulDiv(day - g_firstDay, lpRect->right - lpRect->left, max(1, g_lastDay - g_firstDay));
}

static void FillColor(HDC hDC, int left, int top, int right, int bottom, COLORREF color)
{
    RECT rect = { left, top, right, bottom };
    SetBkColor(hDC, color);
    ExtTextOut(hDC, 0, 0, ETO_OPAQUE, &rect, NULL, 0, NULL);
}

// The first Monday from this day on, December 30, 1899 was a Saturday.
static int NextMonday(int day)
{
    return day + (9 - day % 7) % 7;
}

// Draws the column header of the timeline, the dates of the Mondays instead of the title.
static void DrawTimelineHeader(HWND hwndTree, LPSFTTREE_OWNERDRAW lpDraw)
{
    LPRECT lpRect = &lpDraw->DrawRect;
    HFONT hFont = SftTree_GetHeaderFont(hwndTree);
    HFONT hOldFont = (HFONT) SelectObject(lpDraw->hDC, hFont ? hFont : (HFONT) SendMessage(hwndTree, WM_GETFONT, 0, 0));
    COLORREF oldColor = SetTextColor(lpDraw->hDC, lpDraw->fDarkMode ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_BTNTEXT));
    int oldMode = SetBkMode(lpDraw->hDC, TRANSPARENT);
    int day, end = lpRect->left;        // where the date before ends

    if (lpDraw->fThemed)                // otherwise the background is already there
        DrawThemeBackground(lpDraw->hThemeHeader, lpDraw->hDC, HP_HEADERITEM, HIS_NORMAL, lpRect, NULL);
    for (day = NextMonday(g_firstDay); day < g_lastDay; day += 7) {
        TCHAR szDate[40];
        SIZE size;
        RECT rect = *lpRect;
        rect.left = DayToX(lpRect, day) + lpDraw->gap;
        FormatDay(day, TEXT("MMM d"), szDate, _countof(szDate));
        GetTextExtentPoint32(lpDraw->hDC, szDate, lstrlen(szDate), &size);
        if (rect.left < end || rect.left + size.cx > rect.right)
            continue;                   // no room for this date
        DrawText(lpDraw->hDC, szDate, -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        end = rect.left + size.cx + lpDraw->gap * 2;
    }
    SetBkMode(lpDraw->hDC, oldMode);
    SetTextColor(lpDraw->hDC, oldColor);
    SelectObject(lpDraw->hDC, hOldFont);
}

// Draws the Timeline column. Everything else is drawn by the tree control.
static BOOL CALLBACK OwnerDraw(HWND hwndTree, LPSFTTREE_OWNERDRAW lpDraw, SFTTREE_DWORD_PTR userData)
{
    LPRECT lpRect = &lpDraw->DrawRect;
    LPTASK lpTask;
    COLORREF lineColor, bkColor, color;
    int day, left, right, center, height, line = max(1, MulDiv(1, lpDraw->dpi, 96));

    if (lpDraw->col != COL_TIMELINE)
        return FALSE;
    if (lpDraw->itemType == SFTTREE_OD_COLHEADER && lpDraw->style == SFTTREE_OD_PAINT) {
        DrawTimelineHeader(hwndTree, lpDraw);
        return TRUE;
    }
    if (lpDraw->itemType != SFTTREE_OD_CELL)
        return FALSE;
    if (lpDraw->style == SFTTREE_OD_CALC) {
        SetRect(lpRect, 0, 0, MulDiv(250, lpDraw->dpi, 96), MulDiv(16, lpDraw->dpi, 96));
        return TRUE;
    }

    bkColor = GetBkColor(lpDraw->hDC);
    lineColor = lpDraw->fHighContrast ? GetSysColor(COLOR_GRAYTEXT) : lpDraw->fDarkMode ? RGB(60, 60, 60) : RGB(230, 230, 230);

    // a line for every Monday
    for (day = NextMonday(g_firstDay); day < g_lastDay; day += 7) {
        left = DayToX(lpRect, day);
        FillColor(lpDraw->hDC, left, lpRect->top, left + line, lpRect->bottom, lineColor);
    }

    lpTask = GetTask(hwndTree, lpDraw->index);
    left = DayToX(lpRect, lpTask->start);
    right = max(left + 2 * line, DayToX(lpRect, lpTask->start + lpTask->days));
    center = (lpRect->top + lpRect->bottom) / 2;
    if (IsParentItem(hwndTree, lpDraw->index)) {
        color = lpDraw->fHighContrast ? GetSysColor(COLOR_WINDOWTEXT) : lpDraw->fDarkMode ? RGB(190, 190, 190) : RGB(80, 80, 80);
        height = MulDiv(5, lpDraw->dpi, 96);
        FillColor(lpDraw->hDC, left, center - height / 2, right, center - height / 2 + 2 * line, color);
        FillColor(lpDraw->hDC, left, center - height / 2, left + 2 * line, center + height, color);
        FillColor(lpDraw->hDC, right - 2 * line, center - height / 2, right, center + height, color);
    } else {
        color = lpDraw->fHighContrast ? GetSysColor(COLOR_WINDOWTEXT) : g_owners[lpTask->owner].color;
        height = MulDiv(10, lpDraw->dpi, 96);
        FillColor(lpDraw->hDC, left, center - height / 2, right, center - height / 2 + height, color);
    }

    left = DayToX(lpRect, Today());
    color = lpDraw->fHighContrast ? GetSysColor(COLOR_HIGHLIGHT) : lpDraw->fDarkMode ? RGB(255, 110, 110) : RGB(210, 40, 40);
    FillColor(lpDraw->hDC, left, lpRect->top, left + line, lpRect->bottom, color);
    SetBkColor(lpDraw->hDC, bkColor);
    return TRUE;
}

/**********************************************************************/
/*                          Initialization                            */
/**********************************************************************/

static void InitTree(HWND hwndDlg)
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 150, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Task") },
        { 100, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Owner") },
        { 80, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Start") },
        { 45, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Days") },
        { 80, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, TEXT("Finish") },
        { 250, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, TEXT("Timeline") },
    };
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);
    SFTTREE_DELETEPARM deleteParm = { DeleteTask, 0 };
    SFTTREE_OWNERDRAWPARM drawParm = { OwnerDraw, 0 };
    int i, today = Today();

    SftTree_SetPixelScaling(hwndTree, SFTTREE_PIXELSCALING_STRETCH);
    SftTree_SetAccessibleName(hwndTree, TEXT("Project plan"));
    SftTree_SetColumns(hwndTree, COLUMNS, columns);
    for (i = 0; i < COLUMNS; ++i)
        SftTree_SetHeaderCol(hwndTree, i, columns[i].lpszTitle);
    SftTree_SetShowHeader(hwndTree, TRUE);
    SftTree_SetReorderColumns(hwndTree, TRUE);
    SftTree_SetOpenEnded(hwndTree, TRUE);
    SftTree_SetTreeLineStyle(hwndTree, SFTTREE_TREELINE_AUTOMATIC0);
    SftTree_SetButtons(hwndTree, SFTTREE_BUTTON_AUTOMATIC3);
    SftTree_SetShowButtons(hwndTree, TRUE);
    SftTree_SetShowButton0(hwndTree, TRUE);
    SftTree_SetShowGrid(hwndTree, TRUE);
    SftTree_SetGridStyle(hwndTree, SFTTREE_GRID_HORZ);
    SftTree_SetShowTruncated(hwndTree, TRUE);
    SftTree_SetSelectionStyle(hwndTree, SFTTREE_SELECTION_CELL1FULL | SFTTREE_SELECTION_OUTLINE);
    SftTree_SetSelectionArea(hwndTree, SFTTREE_SELECTIONAREA_ALL);
    SftTree_SetUpdateCaretExpandCollapse(hwndTree, FALSE);
    SftTree_SetDragType(hwndTree, SFTTREE_DRAG_PIXELIMM);
    SftTree_SetDragBitmaps(hwndTree, TRUE);
    SftTree_SetDropHighlightStyle(hwndTree, SFTTREE_DROPHIGHLIGHT_ONTOP);
    SftTree_SetDarkMode(hwndTree, SFTTREE_DARKMODE_AUTO);
    SftTree_SetHighContrastMode(hwndTree, SFTTREE_HIGHCONTRAST_AUTO);
    SftTree_SetDeleteCallback(hwndTree, &deleteParm);
    SftTree_SetOwnerDrawCallback(hwndTree, &drawParm);
    LoadResources(hwndTree);

    SendMessage(hwndTree, WM_SETREDRAW, FALSE, 0);
    for (i = 0; i < PLANITEMS; ++i) {
        int index = SftTree_AddString(hwndTree, g_plan[i].lpszName);
        SftTree_SetItemLevel(hwndTree, index, g_plan[i].level);
        SftTree_SetItemData(hwndTree, index, (SFTTREE_DWORD_PTR) NewTask(g_plan[i].owner, today + g_plan[i].start, g_plan[i].days));
    }
    SendMessage(hwndTree, WM_SETREDRAW, TRUE, 0);
    UpdatePlan(hwndTree);
    SelectOnly(hwndTree, 0);
}

static void OnDpiChanged(HWND hwndTree)
{
    HICON hIcons[3];
    HFONT hBoldFont = g_hBoldFont;

    memcpy(hIcons, g_hIcons, sizeof(hIcons));
    LoadResources(hwndTree);
    UpdatePlan(hwndTree);
    FreeResources(hIcons, hBoldFont);   // no longer used by any item
}

/**********************************************************************/
/*                              Layout                                */
/**********************************************************************/

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const struct { int id, left, top, right, bottom; } g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_HELPTEXT, 0, 100, 100, 100 },
    { IDCANCEL, 100, 100, 100, 100 },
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

/**********************************************************************/
/*                           Dialog Proc                              */
/**********************************************************************/

static void OnTreeNotify(HWND hwndTree, int code)
{
    int index, col;

    switch (code) {
    case SFTTREEN_LBUTTONDOWN_BUTTON:
    case SFTTREEN_LBUTTONDBLCLK_BUTTON:
        index = SftTree_GetExpandCollapseIndex(hwndTree);
        if (SftTree_GetItemExpand(hwndTree, index))
            SftTree_Collapse(hwndTree, index, TRUE);
        else
            SftTree_Expand(hwndTree, index, TRUE, GetKeyState(VK_CONTROL) < 0);
        break;
    case SFTTREEN_EXPANDALL:
        SftTree_Expand(hwndTree, SftTree_GetExpandCollapseIndex(hwndTree), TRUE, TRUE);
        break;
    case SFTTREEN_AUTOEXPANDING:
        SftTree_Expand(hwndTree, SftTree_GetExpandCollapseIndex(hwndTree), TRUE, FALSE);
        break;
    case SFTTREEN_LBUTTONDBLCLK_COLUMNRES:
        SftTree_MakeColumnOptimal(hwndTree, SftTree_GetResizeColumn(hwndTree));
        SftTree_RecalcHorizontalExtent(hwndTree);
        break;

    case SFTTREEN_LBUTTONDBLCLK_TEXT:
        StartEdit(hwndTree, SftTree_GetCaretIndex(hwndTree), SftTree_GetCaretColumn(hwndTree));
        break;
    case SFTTREEN_LBUTTONDOWN_TEXTAGAIN:
        if (SftTree_GetClickAgainPos(hwndTree, &index, &col))
            StartEdit(hwndTree, index, col);
        break;
    case SFTTREEN_VALIDATEEDIT:
        SaveEdit(hwndTree);
        break;
    case SFTTREEN_QUITEDIT:
        QuitEdit(hwndTree);
        break;
    case SFTTREEN_KEYINTERCEPTED:
        OnEditKey(hwndTree);
        break;

    case SFTTREEN_BEGINDRAG:
    case SFTTREEN_DRAGGING:
        OnDragging(hwndTree);
        break;
    case SFTTREEN_ENDDRAG:
    case SFTTREEN_CANCELDRAG:
        OnEndDrag(hwndTree, code == SFTTREEN_ENDDRAG);
        break;

    case SFTTREEN_DPI_CHANGED:
        OnDpiChanged(hwndTree);
        break;
    }
}

INT_PTR CALLBACK MainDialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND hwndTree = GetDlgItem(hwndDlg, IDC_TREE);

    switch (msg) {
    case WM_INITDIALOG:
        SendMessage(hwndDlg, WM_SETICON, ICON_BIG, (LPARAM) LoadIcon(g_hInst, MAKEINTRESOURCE(IDI_APP)));
        InitTree(hwndDlg);
        SetDlgItemText(hwndDlg, IDC_HELPTEXT,
            TEXT("Press F2, double-click a cell or click a selected one again to edit it. Tab and the arrow keys continue with the next cell. ")
            TEXT("Parent items are calculated from their subtasks.\n")
            TEXT("Select tasks with Ctrl or Shift and drag them between other tasks or into one. The context menu has these commands too."));
        SftDarkMode_ApplyToDialog(hwndDlg);
        InitLayout(hwndDlg);
        CenterWindow(hwndDlg);
        return TRUE;

    case WM_SIZE:
    case WM_APP_LAYOUT:
        Layout(hwndDlg);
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

    case WM_CONTEXTMENU:
        if ((HWND) wParam != hwndTree)
            break;
        if (SaveEdit(hwndTree))
            ShowContextMenu(hwndDlg, hwndTree, lParam);
        return TRUE;

    case WM_VKEYTOITEM: {
        int id = 0;
        switch (LOWORD(wParam)) {
        case VK_F2: id = ID_EDIT; break;
        case VK_INSERT: id = GetKeyState(VK_SHIFT) < 0 ? ID_NEWSUBTASK : ID_NEWTASK; break;
        case VK_DELETE: id = ID_DELETE; break;
        }
        if (!id)
            return -1;                  // default action
        OnCommand(hwndTree, id);
        return -2;                      // handled
     }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_TREE:
            OnTreeNotify(hwndTree, HIWORD(wParam));
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        default:
            if (LOWORD(wParam) >= ID_EDIT && LOWORD(wParam) <= ID_COLLAPSEALL) {
                OnCommand(hwndTree, LOWORD(wParam));
                return TRUE;
            }
            break;
        }
        break;

    case WM_DESTROY:
        SftTree_ResetContent(hwndTree); // deletes the tasks
        FreeResources(g_hIcons, g_hBoldFont);
        break;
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
    g_hInst = hinst;

    SftDarkMode_Init();                 /* Dark mode support */
    SftTree_RegisterApp(hinst);         /* Register with SftTree/DLL */

    DialogBox(g_hInst, MAKEINTRESOURCE(IDD_MAIN), NULL, MainDialogProc);

    SftTree_UnregisterApp(hinst);       /* Unregister from SftTree/DLL */

    return 0;
}
