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

enum { COL_TASK, COL_OWNER, COL_START, COL_DAYS, COL_FINISH, COL_TIMELINE, COLUMNS };

#define MAXDAYS     999                 // longest task

static const struct {
    LPCTSTR lpszName;
    COLORREF color;
} g_owners[] = {
    { _T("Anna Berg"), RGB(40, 130, 220) },
    { _T("Joan Keller"), RGB(150, 90, 200) },
    { _T("Li Wei"), RGB(30, 150, 140) },
    { _T("Marco Silva"), RGB(220, 120, 30) },
    { _T("Priya Nair"), RGB(205, 70, 120) },
};
#define OWNERS  _countof(g_owners)

static const struct {
    int level;
    LPCTSTR lpszName;
    int owner;
    int start, days;                    // start in days from today
} g_plan[] = {
    { 0, _T("Contoso Website"), 0 },
    { 1, _T("Planning"), 0 },
    { 2, _T("Collect requirements"), 0, -21, 8 },
    { 2, _T("Interview customers"), 3, -17, 7 },
    { 2, _T("Approve budget"), 1, -10, 3 },
    { 1, _T("Design"), 4 },
    { 2, _T("Page layouts"), 4, -8, 10 },
    { 2, _T("Icons and photos"), 4, 1, 8 },
    { 2, _T("Accessibility review"), 2, 7, 5 },
    { 1, _T("Development"), 3 },
    { 2, _T("Product catalog"), 3, 2, 14 },
    { 2, _T("Shopping cart"), 2, 10, 12 },
    { 2, _T("Payment service"), 2, 20, 9 },
    { 1, _T("Launch"), 1 },
    { 2, _T("Load test"), 3, 29, 4 },
    { 2, _T("Announcement"), 1, 31, 3 },
    { 2, _T("Go live"), 0, 34, 1 },
    { 0, _T("Office Move"), 1 },
    { 1, _T("Compare quotes"), 1, -6, 5 },
    { 1, _T("Sign contract"), 1, 3, 2 },
    { 1, _T("Pack and move"), 0, 15, 6 },
};
#define PLANITEMS   _countof(g_plan)

TASK* CMainDlg::GetTask(int index)
{
    return (TASK*) m_Tree.GetItemData(index);
}

int CMainDlg::FindTask(TASK* lpTask)
{
    int index;
    for (index = m_Tree.GetCount() - 1; index >= 0 && GetTask(index) != lpTask; --index)
        ;
    return index;
}

static TASK* NewTask(int owner, int start, int days)
{
    TASK* lpTask = new TASK;
    lpTask->owner = owner;
    lpTask->start = start;
    lpTask->days = days;
    return lpTask;
}

// The tree control calls this for every item that is deleted.
static void CALLBACK DeleteTask(HWND hwndTree, int index, SFTTREE_DWORD_PTR itemData, SFTTREE_DWORD_PTR userData)
{
    delete (TASK*) itemData;
}

static int Today(void)
{
    SYSTEMTIME st;
    double date;
    GetLocalTime(&st);
    SystemTimeToVariantTime(&st, &date);
    return (int) date;
}

static CString FormatDay(int day, LPCTSTR lpszFormat = NULL)
{
    SYSTEMTIME st;
    TCHAR szText[80] = { 0 };
    if (VariantTimeToSystemTime(day, &st))
        GetDateFormat(LOCALE_USER_DEFAULT, lpszFormat ? 0 : DATE_SHORTDATE, &st, lpszFormat, szText, 80);
    return szText;
}

BOOL CMainDlg::IsParentItem(int index)
{
    return m_Tree.GetDependentCount(index, FALSE) > 0;
}

// Returns the last item of a branch, which is the item itself or its last dependent.
int CMainDlg::LastOfBranch(int index)
{
    return index + m_Tree.GetDependentCount(index, TRUE);
}

/////////////////////////////////////////////////////////////////////////////
// Pictures and Fonts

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

int CMainDlg::Scale(int pixels)
{
    return MulDiv(pixels, m_Tree.GetDPI(), 96);
}

static void FreeIcons(HICON hIcons[3])
{
    for (int i = 0; i < 3; ++i)
        if (hIcons[i])
            DestroyIcon(hIcons[i]);
}

// Loads the pictures and the bold font for the monitor that shows the tree control.
void CMainDlg::LoadResources()
{
    static const SHSTOCKICONID ids[3] = { SIID_FOLDER, SIID_FOLDEROPEN, SIID_DOCNOASSOC };
    SFTTREE_CELLINFOPARM info;
    SFT_PICTURE pictures[3];
    LOGFONT lf;

    for (int i = 0; i < 3; ++i) {
        m_hIcons[i] = LoadStockIcon(ids[i], Scale(16));
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureIcon(&pictures[i], m_hIcons[i]);
    }
    m_Tree.SetPictures(pictures);

    // the size of cell pictures is registered before they are used
    memset(&info, 0, sizeof(info));
    info.index = -1;
    Sft_SetPictureColorSample(&info.Cell.CellPicture1, Scale(9), Scale(9), 0, 0);
    m_Tree.SetCellInfo(&info);

    m_Tree.GetFont()->GetLogFont(&lf);
    lf.lfWeight = FW_BOLD;
    m_BoldFont.CreateFontIndirect(&lf);
}

/////////////////////////////////////////////////////////////////////////////
// Plan

void CMainDlg::ShowTask(int index)
{
    TASK* lpTask = GetTask(index);
    BOOL fParent = IsParentItem(index);
    int size = Scale(9);
    CString strText;

    m_Tree.SetText(index, COL_OWNER, g_owners[lpTask->owner].lpszName);
    m_Tree.SetText(index, COL_START, FormatDay(lpTask->start));
    strText.Format(_T("%d"), lpTask->days);
    m_Tree.SetText(index, COL_DAYS, strText);
    m_Tree.SetText(index, COL_FINISH, FormatDay(lpTask->start + lpTask->days - 1));

    for (int col = 0; col < COLUMNS; ++col) {
        SFTTREE_CELLINFOPARM info;
        BOOL fCalculated = col >= COL_FINISH || (fParent && col >= COL_START);
        memset(&info, 0, sizeof(info));
        info.index = index;
        info.iCol = col;
        m_Tree.GetCellInfo(&info);
        info.Cell.hFont = fParent ? (HFONT) m_BoldFont : NULL;
        // the tree control only stores this flag, it is used by StartEdit
        info.Cell.flag2 = fCalculated ? SFTTREECELL_EDITIGNORE : 0;
        if (col == COL_OWNER)
            Sft_SetPictureColorSample(&info.Cell.CellPicture1, size, size, g_owners[lpTask->owner].color, g_owners[lpTask->owner].color);
        m_Tree.SetCellInfo(&info);
    }
}

// Calculates the parent items from their subtasks, from the last item to the first, so children come before their parents.
void CMainDlg::UpdatePlan()
{
    m_Tree.SetRedraw(FALSE);
    m_firstDay = INT_MAX;
    m_lastDay = INT_MIN;
    for (int index = m_Tree.GetCount() - 1; index >= 0; --index) {
        TASK* lpTask = GetTask(index);
        int child = m_Tree.GetDependent(index, SFTTREE_DEPENDENT_FIRST);
        if (child >= 0) {
            int start = INT_MAX, end = INT_MIN;
            for ( ; child >= 0; child = m_Tree.GetSibling(child, SFTTREE_SIBLING_NEXT)) {
                TASK* lpChild = GetTask(child);
                start = min(start, lpChild->start);
                end = max(end, lpChild->start + lpChild->days);
            }
            lpTask->start = start;
            lpTask->days = end - start;
        }
        m_firstDay = min(m_firstDay, lpTask->start - 2);
        m_lastDay = max(m_lastDay, lpTask->start + lpTask->days + 1);
        ShowTask(index);
    }
    m_Tree.SetRedraw(TRUE);
    m_Tree.Invalidate();
}

// Moves a branch in front of the item "to" and gives it another level. Returns its new index.
int CMainDlg::MoveBranch(int from, int to, int level)
{
    int count = LastOfBranch(from) - from + 1;
    int levels = level - m_Tree.GetItemLevel(from);
    BOOL fExpanded = m_Tree.GetItemExpand(from);

    if (to >= from && to <= from + count)
        to = from;                      // stays where it is
    else {
        m_Tree.MoveItems(from, count, to);   // expands the items it moves
        if (to > from)
            to -= count;
    }
    for (int i = to; i < to + count; ++i)
        m_Tree.SetItemLevel(i, m_Tree.GetItemLevel(i) + levels);
    if (count > 1 && !fExpanded)
        m_Tree.Collapse(to, TRUE);
    return to;
}

void CMainDlg::SelectOnly(int index)
{
    m_Tree.SelItemRange(FALSE, 0, m_Tree.GetCount() - 1);
    if (index >= 0) {
        m_Tree.SetSel(index, TRUE);
        m_Tree.SetCaretIndex(index);
        m_Tree.MakeRowVisible(index);
    }
}

// Returns the selected tasks without those whose parent item is selected too, because they go where the parent goes.
void CMainDlg::GetSelectedBranches(CArray<TASK*>& tasks)
{
    for (int index = 0; index < m_Tree.GetCount(); ++index)
        if (m_Tree.GetSel(index) > 0) {
            tasks.Add(GetTask(index));
            index = LastOfBranch(index);
        }
}

/////////////////////////////////////////////////////////////////////////////
// Editing

BOOL CMainDlg::IsEditable(int index, int col)
{
    SFTTREE_CELLINFOPARM info;

    if (m_Tree.GetItemEditIgnore(index))
        return FALSE;
    info.index = index;
    info.iCol = col;
    m_Tree.GetCellInfo(&info);
    return (info.Cell.flag2 & SFTTREECELL_EDITIGNORE) == 0;
}

void CMainDlg::StartEdit(int index, int col)
{
    CRect rect;
    CString strText;
    BYTE keys[256];
    TEXTMETRIC tm;

    if (!IsEditable(index, col))
        return;
    SelectOnly(index);
    m_Tree.MakeCellVisible(index, col);
    if (!m_Tree.GetDisplayCellRect(index, col, TRUE, &rect, NULL))
        return;
    m_Tree.AdjustCellEditRect(index, col, &rect);
    m_Tree.GetText(index, col, strText);

    // the height fits the font, which can be higher than the cell
    {
        CClientDC dc(&m_Tree);
        CFont* pOldFont = dc.SelectObject(m_Tree.GetFont());
        dc.GetTextMetrics(&tm);
        dc.SelectObject(pOldFont);
    }
    int height = max(rect.Height(), tm.tmHeight + Scale(col == COL_OWNER ? 8 : 5));
    rect.top -= (height - rect.Height()) / 2;
    rect.bottom = rect.top + height;

    CWnd* pParent = m_Tree.GetCellEditWindow(index, col);
    if (col == COL_OWNER) {
        rect.bottom = rect.top + height * 8;
        if (!m_Owners.Create(WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST, rect, pParent, IDC_EDIT))
            return;
        m_Owners.SetFont(m_Tree.GetFont());
        m_Owners.SetItemHeight(-1, height - Scale(6));
        for (int i = 0; i < OWNERS; ++i)
            m_Owners.AddString(g_owners[i].lpszName);
        m_Owners.SetCurSel(GetTask(index)->owner);
        SftDarkMode_ApplyToComboBox(m_Owners.m_hWnd);
        m_pEdit = &m_Owners;
    } else {
        if (!m_Edit.Create(WS_CHILD | WS_BORDER | ES_AUTOHSCROLL | (col == COL_DAYS ? ES_RIGHT | ES_NUMBER : 0), rect, pParent, IDC_EDIT))
            return;
        m_Edit.SetFont(m_Tree.GetFont());
        m_Edit.SetWindowText(strText);
        m_Edit.LimitText(100);
        m_Edit.SetSel(0, -1);
        SftDarkMode_ApplyToControl(m_Edit.m_hWnd);
        m_pEdit = &m_Edit;
    }
    m_editIndex = index;
    m_editCol = col;
    m_pEdit->ShowWindow(SW_SHOW);
    m_pEdit->SetFocus();

    // The tree control sends SFTTREEN_KEYINTERCEPTED for these keys
    memset(keys, 0, sizeof(keys));
    keys[VK_TAB] = SFTTREE_HANDLEPURE | SFTTREE_HANDLESHIFT;
    keys[VK_RETURN] = keys[VK_ESCAPE] = SFTTREE_HANDLEPURE;
    if (col != COL_OWNER)
        keys[VK_UP] = keys[VK_DOWN] = SFTTREE_HANDLEPURE;
    m_Tree.SetKeyHandling(keys);
}

void CMainDlg::OnTreeQuitEdit()
{
    CWnd* pEdit = m_pEdit;

    if (!pEdit)
        return;
    BOOL fFocus = GetFocus() == pEdit;
    m_pEdit = NULL;                     // losing the focus sends SFTTREEN_VALIDATEEDIT
    pEdit->DestroyWindow();
    if (fFocus)
        m_Tree.SetFocus();
}

// Saves what was entered. Returns FALSE if it isn't valid, then editing continues.
BOOL CMainDlg::SaveEdit()
{
    CString strText;
    LPCWSTR lpszError = NULL;
    DATE date;
    int days;

    if (!m_pEdit)
        return TRUE;
    TASK* lpTask = GetTask(m_editIndex);
    m_pEdit->GetWindowText(strText);
    switch (m_editCol) {
    case COL_TASK:
        if (strText.IsEmpty())
            lpszError = L"Enter a name for the task.";
        else
            m_Tree.SetText(m_editIndex, COL_TASK, strText);
        break;
    case COL_OWNER:
        lpTask->owner = max(0, m_Owners.GetCurSel());
        break;
    case COL_START:
        if (SUCCEEDED(VarDateFromStr(CStringW(strText), LOCALE_USER_DEFAULT, VAR_DATEVALUEONLY, &date)) && date >= 1)
            lpTask->start = (int) date;
        else
            lpszError = L"Enter a date.";
        break;
    case COL_DAYS:
        days = _ttoi(strText);
        if (days >= 1 && days <= MAXDAYS)
            lpTask->days = days;
        else
            lpszError = L"Enter a number of days from 1 to 999.";
        break;
    }
    if (lpszError) {
        m_Edit.SetFocus();
        m_Edit.SetSel(0, -1);
        m_Edit.ShowBalloonTip(L"Not valid", lpszError, TTI_WARNING);
        return FALSE;
    }
    OnTreeQuitEdit();
    UpdatePlan();
    return TRUE;
}

// Edits the next or previous cell that can be edited, in the order the columns are displayed.
void CMainDlg::EditNextCell(int step)
{
    int index = m_editIndex;
    int first = m_Tree.GetFirstDisplayColumn(), last = m_Tree.GetLastDisplayColumn();
    int col = m_Tree.GetDisplayColumn(m_editCol);

    while (index >= 0) {
        col += step;
        if (col < first || col > last) {
            col = step > 0 ? first : last;
            index = step > 0 ? m_Tree.GetNextShown(index) : index > 0 ? m_Tree.GetPrevShown(index) : -1;
        }
        if (index >= 0 && IsEditable(index, m_Tree.GetRealColumn(col))) {
            StartEdit(index, m_Tree.GetRealColumn(col));
            return;
        }
    }
}

// Edits the same column of the next or previous item where it can be edited.
void CMainDlg::EditNextRow(int step)
{
    int index = m_editIndex;

    do {
        index = step > 0 ? m_Tree.GetNextShown(index) : index > 0 ? m_Tree.GetPrevShown(index) : -1;
    } while (index >= 0 && !IsEditable(index, m_editCol));
    StartEdit(index >= 0 ? index : m_editIndex, m_editCol);
}

void CMainDlg::OnTreeEditKey()
{
    TCHAR vk;
    BYTE mask;

    m_Tree.GetKeyHandling(NULL, &vk, &mask);
    if (vk == VK_ESCAPE)
        OnTreeQuitEdit();
    else if (SaveEdit()) {
        if (vk == VK_TAB)
            EditNextCell((mask & SFTTREE_HANDLESHIFT) ? -1 : 1);
        else if (vk == VK_UP || vk == VK_DOWN)
            EditNextRow(vk == VK_DOWN ? 1 : -1);
    }
}

/////////////////////////////////////////////////////////////////////////////
// Commands

void CMainDlg::InsertTask(int current, BOOL fSubtask)
{
    TASK* lpTask = current >= 0 ? NewTask(GetTask(current)->owner, GetTask(current)->start, 1) : NewTask(0, Today(), 1);
    int level = current >= 0 ? m_Tree.GetItemLevel(current) : 0;
    int index;

    if (!lpTask)
        return;
    if (current >= 0)
        m_Tree.Expand(current, TRUE, FALSE);
    index = m_Tree.InsertString(current >= 0 ? LastOfBranch(current) + 1 : -1, _T("New task"));
    m_Tree.SetItemData(index, (SFTTREE_DWORD_PTR) lpTask);
    m_Tree.SetItemLevel(index, fSubtask && current >= 0 ? level + 1 : level);
    UpdatePlan();
    StartEdit(index, COL_TASK);
}

void CMainDlg::DuplicateBranch(int index)
{
    int count;

    m_Tree.Expand(index, TRUE, TRUE);
    count = LastOfBranch(index) - index + 1;
    m_Tree.CopyItems(index, count, index + count);
    for (int i = index + count; i < index + 2 * count; ++i) {
        // the copied item still points to the original's task
        TASK* lpTask = GetTask(i - count);
        m_Tree.SetItemData(i, (SFTTREE_DWORD_PTR) NewTask(lpTask->owner, lpTask->start, lpTask->days));
    }
    UpdatePlan();
    SelectOnly(index + count);
}

void CMainDlg::DeleteSelection()
{
    CArray<TASK*> tasks;
    int index = 0;

    GetSelectedBranches(tasks);
    m_Tree.SetRedraw(FALSE);
    for (int i = 0; i < tasks.GetCount(); ++i) {
        index = FindTask(tasks[i]);
        for (int last = LastOfBranch(index); last >= index; --last)
            m_Tree.DeleteString(last);
    }
    m_Tree.SetRedraw(TRUE);
    UpdatePlan();
    if (tasks.GetCount() > 0)
        SelectOnly(min(index, m_Tree.GetCount() - 1));
}

// Where the current item goes with a command. Returns FALSE if it can't go there.
BOOL CMainDlg::GetMoveTarget(UINT id, int index, int& to, int& level)
{
    int previous = m_Tree.GetSibling(index, SFTTREE_SIBLING_PREV);
    int next = m_Tree.GetSibling(index, SFTTREE_SIBLING_NEXT);
    int parent = m_Tree.GetParent(index);

    level = m_Tree.GetItemLevel(index);
    switch (id) {
    case ID_MOVEUP:
        to = previous;
        return previous >= 0;
    case ID_MOVEDOWN:
        to = next >= 0 ? LastOfBranch(next) + 1 : -1;
        return next >= 0;
    case ID_INDENT:                     // becomes the last subtask of the item before it
        to = index;
        ++level;
        return previous >= 0;
    case ID_OUTDENT:                    // goes behind its parent item
        to = parent >= 0 ? LastOfBranch(parent) + 1 : -1;
        --level;
        return parent >= 0;
    }
    return FALSE;
}

void CMainDlg::OnTaskCommand(UINT id)
{
    int index = m_Tree.GetCaretIndex(), to, level;

    if (m_Tree.GetCount() == 0 && id != ID_NEWTASK)
        return;
    switch (id) {
    case ID_EDIT: StartEdit(index, COL_TASK); break;
    case ID_NEWTASK: InsertTask(m_Tree.GetCount() > 0 ? index : -1, FALSE); break;
    case ID_NEWSUBTASK: InsertTask(index, TRUE); break;
    case ID_DUPLICATE: DuplicateBranch(index); break;
    case ID_DELETE: DeleteSelection(); break;
    case ID_EXPANDALL:
    case ID_COLLAPSEALL:
        m_Tree.SetRedraw(FALSE);
        for (index = 0; index >= 0; index = m_Tree.GetSibling(index, SFTTREE_SIBLING_NEXT))
            if (id == ID_EXPANDALL)
                m_Tree.Expand(index, TRUE, TRUE);
            else
                m_Tree.Collapse(index, TRUE);
        if (id == ID_COLLAPSEALL)
            SelectOnly(m_Tree.GetCaretIndex());     // the selected items may be hidden now
        m_Tree.SetRedraw(TRUE);
        m_Tree.Invalidate();
        break;
    default:
        if (GetMoveTarget(id, index, to, level)) {
            if (id == ID_INDENT)
                m_Tree.Expand(m_Tree.GetSibling(index, SFTTREE_SIBLING_PREV), TRUE, FALSE);
            index = MoveBranch(index, to, level);
            UpdatePlan();
            SelectOnly(index);
        }
        break;
    }
}

// The menu opens at the mouse pointer, or below the current item when it was opened with the keyboard.
void CMainDlg::OnContextMenu(CWnd* pWnd, CPoint pt)
{
    static const UINT moves[] = { ID_MOVEUP, ID_MOVEDOWN, ID_INDENT, ID_OUTDENT };
    int index = m_Tree.GetCaretIndex(), to, level;
    CMenu menu;
    CRect rect;

    if (pWnd != &m_Tree || !SaveEdit())
        return;
    if (pt.x == -1 && pt.y == -1) {
        pt = CPoint(0, 0);
        m_Tree.MakeRowVisible(index);
        if (m_Tree.GetDisplayCellRect(index, COL_TASK, TRUE, &rect, NULL))
            pt = CPoint(rect.left, rect.bottom);
        m_Tree.ClientToScreen(&pt);
    } else {
        CPoint ptTree = pt;
        m_Tree.ScreenToClient(&ptTree);
        index = m_Tree.CalcIndexFromPointEx(&ptTree);
        if (index >= 0 && index < m_Tree.GetCount()) {
            if (m_Tree.GetSel(index) > 0)
                m_Tree.SetCaretIndex(index);
            else
                SelectOnly(index);
        }
        index = m_Tree.GetCaretIndex();
    }

    menu.LoadMenu(IDR_CONTEXT);
    CMenu* pPopup = menu.GetSubMenu(0);
    BOOL fItem = m_Tree.GetCount() > 0;
    for (UINT id = ID_EDIT; id <= ID_COLLAPSEALL; ++id)
        pPopup->EnableMenuItem(id, fItem || id == ID_NEWTASK ? MF_ENABLED : MF_GRAYED);
    for (int i = 0; fItem && i < _countof(moves); ++i)
        pPopup->EnableMenuItem(moves[i], GetMoveTarget(moves[i], index, to, level) ? MF_ENABLED : MF_GRAYED);
    pPopup->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, this);
}

/////////////////////////////////////////////////////////////////////////////
// Drag and Drop

// The upper third of an item stands for the place in front of it, the rest for the item itself.
BOOL CMainDlg::GetDropPlace(DROPPLACE& place)
{
    LPSFTTREE_DRAGINFO lpInfo = m_Tree.GetDragInfo();
    CPoint pt = lpInfo->ptDrag;
    CRect rect;

    if (lpInfo->hwnd != m_Tree.m_hWnd)
        return FALSE;
    m_Tree.ScreenToClient(&pt);
    place.item = m_Tree.CalcIndexFromPointEx(&pt);
    place.fInto = FALSE;
    if (place.item < 0)
        return FALSE;
    if (place.item >= m_Tree.GetCount())
        return TRUE;                    // behind the last item
    if (m_Tree.GetItemRect(place.item, &rect) == 0)
        place.fInto = pt.y >= rect.top + rect.Height() / 3;

    // a task can't be moved into itself
    for (int index = place.item; index >= 0; index = m_Tree.GetParent(index))
        if (m_Tree.GetSel(index) > 0)
            return FALSE;
    return TRUE;
}

void CMainDlg::OnTreeDragging()
{
    DROPPLACE place;
    BOOL fDropOK = GetDropPlace(place);

    m_Tree.GetDragInfo()->fDropOK = fDropOK;
    if (!fDropOK) {
        m_Tree.StopAutoExpandTimer();
        m_Tree.SetDropHighlight(-1, FALSE);
        return;
    }
    DWORD style = place.fInto ? SFTTREE_DROPHIGHLIGHT_ONTOP : SFTTREE_DROPHIGHLIGHT_BETWEEN;
    if (place.item == m_Tree.GetDropHighlight() && style == m_Tree.GetDropHighlightStyle())
        return;
    m_Tree.SetDropHighlight(-1, FALSE);
    m_Tree.SetDropHighlightStyle(style);
    m_Tree.SetDropHighlight(place.item, TRUE);
    if (place.fInto && IsParentItem(place.item) && !m_Tree.GetItemExpand(place.item))
        m_Tree.StartAutoExpandTimer(place.item, FALSE, 700);
    else
        m_Tree.StopAutoExpandTimer();
}

void CMainDlg::OnTreeCancelDrag()
{
    m_Tree.StopAutoExpandTimer();
    m_Tree.SetDropHighlight(-1, FALSE);
}

void CMainDlg::OnTreeEndDrag()
{
    DROPPLACE place;
    BOOL fDrop = GetDropPlace(place);
    CArray<TASK*> tasks;
    int i;

    OnTreeCancelDrag();                 // removes the highlighting
    if (!fDrop)
        return;

    int to = place.item, level = 0;
    if (place.item < m_Tree.GetCount()) {
        level = m_Tree.GetItemLevel(place.item);
        if (place.fInto) {
            m_Tree.Expand(place.item, TRUE, FALSE);
            to = LastOfBranch(place.item) + 1;
            ++level;
        }
    }
    GetSelectedBranches(tasks);
    m_Tree.SetRedraw(FALSE);
    for (i = 0; i < tasks.GetCount(); ++i) {
        int index = MoveBranch(FindTask(tasks[i]), to, level);
        to = LastOfBranch(index) + 1;
    }
    m_Tree.SelItemRange(FALSE, 0, m_Tree.GetCount() - 1);
    for (i = 0; i < tasks.GetCount(); ++i)
        m_Tree.SetSel(FindTask(tasks[i]), TRUE);
    if (tasks.GetCount() > 0)
        m_Tree.SetCaretIndex(FindTask(tasks[0]));
    m_Tree.SetRedraw(TRUE);
    UpdatePlan();
}

/////////////////////////////////////////////////////////////////////////////
// Timeline

int CMainDlg::DayToX(LPCRECT lpRect, int day)
{
    return lpRect->left + MulDiv(day - m_firstDay, lpRect->right - lpRect->left, max(1, m_lastDay - m_firstDay));
}

// The first Monday from this day on, December 30, 1899 was a Saturday.
static int NextMonday(int day)
{
    return day + (9 - day % 7) % 7;
}

// Draws the Timeline column. Everything else is drawn by the tree control.
BOOL CALLBACK CMainDlg::OwnerDraw(HWND hwndTree, LPSFTTREE_OWNERDRAW lpDraw, SFTTREE_DWORD_PTR userData)
{
    CMainDlg* pDlg = (CMainDlg*) userData;

    if (lpDraw->col != COL_TIMELINE)
        return FALSE;
    if (lpDraw->itemType == SFTTREE_OD_COLHEADER && lpDraw->style == SFTTREE_OD_PAINT) {
        pDlg->DrawTimelineHeader(lpDraw);
        return TRUE;
    }
    if (lpDraw->itemType != SFTTREE_OD_CELL)
        return FALSE;
    if (lpDraw->style == SFTTREE_OD_CALC)
        SetRect(&lpDraw->DrawRect, 0, 0, MulDiv(250, lpDraw->dpi, 96), MulDiv(16, lpDraw->dpi, 96));
    else
        pDlg->DrawTimeline(lpDraw);
    return TRUE;
}

void CMainDlg::DrawTimeline(LPSFTTREE_OWNERDRAW lpDraw)
{
    CDC* pDC = CDC::FromHandle(lpDraw->hDC);
    CRect rect(lpDraw->DrawRect);
    int line = max(1, MulDiv(1, lpDraw->dpi, 96));
    COLORREF bkColor = pDC->GetBkColor(), color;

    // a line for every Monday
    color = lpDraw->fHighContrast ? GetSysColor(COLOR_GRAYTEXT) : lpDraw->fDarkMode ? RGB(60, 60, 60) : RGB(230, 230, 230);
    for (int day = NextMonday(m_firstDay); day < m_lastDay; day += 7)
        pDC->FillSolidRect(DayToX(rect, day), rect.top, line, rect.Height(), color);

    TASK* lpTask = GetTask(lpDraw->index);
    int left = DayToX(rect, lpTask->start);
    int right = max(left + 2 * line, DayToX(rect, lpTask->start + lpTask->days));
    int center = (rect.top + rect.bottom) / 2;
    if (IsParentItem(lpDraw->index)) {
        int height = MulDiv(5, lpDraw->dpi, 96), top = center - height / 2;
        color = lpDraw->fHighContrast ? GetSysColor(COLOR_WINDOWTEXT) : lpDraw->fDarkMode ? RGB(190, 190, 190) : RGB(80, 80, 80);
        pDC->FillSolidRect(left, top, right - left, 2 * line, color);
        pDC->FillSolidRect(left, top, 2 * line, center + height - top, color);
        pDC->FillSolidRect(right - 2 * line, top, 2 * line, center + height - top, color);
    } else {
        int height = MulDiv(10, lpDraw->dpi, 96);
        color = lpDraw->fHighContrast ? GetSysColor(COLOR_WINDOWTEXT) : g_owners[lpTask->owner].color;
        pDC->FillSolidRect(left, center - height / 2, right - left, height, color);
    }

    color = lpDraw->fHighContrast ? GetSysColor(COLOR_HIGHLIGHT) : lpDraw->fDarkMode ? RGB(255, 110, 110) : RGB(210, 40, 40);
    pDC->FillSolidRect(DayToX(rect, Today()), rect.top, line, rect.Height(), color);
    pDC->SetBkColor(bkColor);
}

// The column header shows the dates of the Mondays instead of the title.
void CMainDlg::DrawTimelineHeader(LPSFTTREE_OWNERDRAW lpDraw)
{
    CDC* pDC = CDC::FromHandle(lpDraw->hDC);
    CFont* pFont = m_Tree.GetHeaderFont();
    CFont* pOldFont = pDC->SelectObject(pFont ? pFont : m_Tree.GetFont());
    COLORREF oldColor = pDC->SetTextColor(lpDraw->fDarkMode ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_BTNTEXT));
    int oldMode = pDC->SetBkMode(TRANSPARENT);
    int end = lpDraw->DrawRect.left;    // where the date before ends

    if (lpDraw->fThemed)                // otherwise the background is already there
        DrawThemeBackground(lpDraw->hThemeHeader, lpDraw->hDC, HP_HEADERITEM, HIS_NORMAL, &lpDraw->DrawRect, NULL);
    for (int day = NextMonday(m_firstDay); day < m_lastDay; day += 7) {
        CString date = FormatDay(day, _T("MMM d"));
        CRect rect(lpDraw->DrawRect);
        int width = pDC->GetTextExtent(date).cx;
        rect.left = DayToX(&lpDraw->DrawRect, day) + lpDraw->gap;
        if (rect.left < end || rect.left + width > rect.right)
            continue;                   // no room for this date
        pDC->DrawText(date, rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        end = rect.left + width + lpDraw->gap * 2;
    }
    pDC->SetBkMode(oldMode);
    pDC->SetTextColor(oldColor);
    pDC->SelectObject(pOldFont);
}

/////////////////////////////////////////////////////////////////////////////
// Initialization

void CMainDlg::InitTree()
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 150, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Task") },
        { 100, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Owner") },
        { 80, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, _T("Start") },
        { 45, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, _T("Days") },
        { 80, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, _T("Finish") },
        { 250, ES_LEFT, ES_LEFT | SFTTREE_HEADER_UP, _T("Timeline") },
    };
    SFTTREE_DELETEPARM deleteParm = { DeleteTask, 0 };
    SFTTREE_OWNERDRAWPARM drawParm = { OwnerDraw, (SFTTREE_DWORD_PTR) this };
    int i, today = Today();

    m_Tree.SetPixelScaling(SFTTREE_PIXELSCALING_STRETCH);
    m_Tree.SetAccessibleName(_T("Project plan"));
    m_Tree.SetColumns(COLUMNS, columns);
    for (i = 0; i < COLUMNS; ++i)
        m_Tree.SetHeader(i, columns[i].lpszTitle);
    m_Tree.SetShowHeader(TRUE);
    m_Tree.SetReorderColumns(TRUE);
    m_Tree.SetOpenEnded(TRUE);
    m_Tree.SetTreeLineStyle(SFTTREE_TREELINE_AUTOMATIC0);
    m_Tree.SetButtons(SFTTREE_BUTTON_AUTOMATIC3);
    m_Tree.SetShowButtons(TRUE);
    m_Tree.SetShowButton0(TRUE);
    m_Tree.SetShowGrid(TRUE);
    m_Tree.SetGridStyle(SFTTREE_GRID_HORZ);
    m_Tree.SetShowTruncated(TRUE);
    m_Tree.SetSelectionStyle(SFTTREE_SELECTION_CELL1FULL | SFTTREE_SELECTION_OUTLINE);
    m_Tree.SetSelectionArea(SFTTREE_SELECTIONAREA_ALL);
    m_Tree.SetUpdateCaretExpandCollapse(FALSE);
    m_Tree.SetDragType(SFTTREE_DRAG_PIXELIMM);
    m_Tree.SetDragBitmaps(TRUE);
    m_Tree.SetDropHighlightStyle(SFTTREE_DROPHIGHLIGHT_ONTOP);
    m_Tree.SetDarkMode(SFTTREE_DARKMODE_AUTO);
    m_Tree.SetHighContrastMode(SFTTREE_HIGHCONTRAST_AUTO);
    m_Tree.SetDeleteCallback(&deleteParm);
    m_Tree.SetOwnerDrawCallback(&drawParm);
    LoadResources();

    m_Tree.SetRedraw(FALSE);
    for (i = 0; i < PLANITEMS; ++i) {
        int index = m_Tree.AddString(g_plan[i].lpszName);
        m_Tree.SetItemLevel(index, g_plan[i].level);
        m_Tree.SetItemData(index, (SFTTREE_DWORD_PTR) NewTask(g_plan[i].owner, today + g_plan[i].start, g_plan[i].days));
    }
    m_Tree.SetRedraw(TRUE);
    UpdatePlan();
    SelectOnly(0);
}

void CMainDlg::OnTreeDpiChanged()
{
    HICON hIcons[3];
    CFont oldFont;

    memcpy(hIcons, m_hIcons, sizeof(hIcons));
    oldFont.Attach(m_BoldFont.Detach());
    LoadResources();
    UpdatePlan();
    FreeIcons(hIcons);                  // no longer used by any item
}

/////////////////////////////////////////////////////////////////////////////
// Layout

// How far the edges of the controls move when the dialog grows, in percent of its additional width and height
static const CDialogLayout::ANCHOR g_anchors[] = {
    { IDC_TREE, 0, 0, 100, 100 },
    { IDC_HELPTEXT, 0, 100, 100, 100 },
    { IDCANCEL, 100, 100, 100, 100 },
    { 0, 100, 0, 100, 0 },              // all others
};

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_WM_CONTEXTMENU()
    ON_WM_VKEYTOITEM()
    ON_COMMAND_RANGE(ID_EDIT, ID_COLLAPSEALL, OnTaskCommand)
    ON_SFTTREEN_LBUTTONDOWN_BUTTON(IDC_TREE, OnTreeButton)
    ON_SFTTREEN_LBUTTONDBLCLK_BUTTON(IDC_TREE, OnTreeButton)
    ON_SFTTREEN_EXPANDALL(IDC_TREE, OnTreeExpandAll)
    ON_SFTTREEN_AUTOEXPANDING(IDC_TREE, OnTreeAutoExpand)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMNRES(IDC_TREE, OnTreeResizeDoubleClick)
    ON_SFTTREEN_LBUTTONDBLCLK_TEXT(IDC_TREE, OnTreeDoubleClick)
    ON_SFTTREEN_LBUTTONDOWN_TEXTAGAIN(IDC_TREE, OnTreeClickAgain)
    ON_SFTTREEN_VALIDATEEDIT(IDC_TREE, OnTreeValidateEdit)
    ON_SFTTREEN_QUITEDIT(IDC_TREE, OnTreeQuitEdit)
    ON_SFTTREEN_KEYINTERCEPTED(IDC_TREE, OnTreeEditKey)
    ON_SFTTREEN_BEGINDRAG(IDC_TREE, OnTreeDragging)
    ON_SFTTREEN_DRAGGING(IDC_TREE, OnTreeDragging)
    ON_SFTTREEN_ENDDRAG(IDC_TREE, OnTreeEndDrag)
    ON_SFTTREEN_CANCELDRAG(IDC_TREE, OnTreeCancelDrag)
    ON_CONTROL(SFTTREEN_DPI_CHANGED, IDC_TREE, OnTreeDpiChanged)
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
    m_firstDay = m_lastDay = 0;
    m_pEdit = NULL;
    m_editIndex = m_editCol = 0;
}

void CMainDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE, m_Tree);
}

LRESULT CMainDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    // SftDarkMode handles WM_CTLCOLOR*, WM_ERASEBKGND and other messages in dark mode
    INT_PTR dmResult;
    if (SftDarkMode_HandleDialogMessage(m_hWnd, message, wParam, lParam, &dmResult))
        return dmResult;
    return CDialog::WindowProc(message, wParam, lParam);
}

BOOL CMainDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    SetIcon(m_hIcon, TRUE);

    InitTree();
    SetDlgItemText(IDC_HELPTEXT,
        _T("Press F2, double-click a cell or click a selected one again to edit it. Tab and the arrow keys continue with the next cell. ")
        _T("Parent items are calculated from their subtasks.\n")
        _T("Select tasks with Ctrl or Shift and drag them between other tasks or into one. The context menu has these commands too."));
    SftDarkMode_ApplyToDialog(m_hWnd);
    m_Layout.Init(this, g_anchors, m_Tree.GetDPI());
    CenterWindow();
    return TRUE;
}

void CMainDlg::OnOK()
{
    // the Enter key doesn't close the dialog
}

void CMainDlg::OnDestroy()
{
    m_Tree.ResetContent();              // deletes the tasks
    FreeIcons(m_hIcons);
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
    return 0;
}

int CMainDlg::OnVKeyToItem(UINT vk, CListBox* pTree, UINT index)
{
    switch (vk) {
    case VK_F2: OnTaskCommand(ID_EDIT); break;
    case VK_INSERT: OnTaskCommand(GetKeyState(VK_SHIFT) < 0 ? ID_NEWSUBTASK : ID_NEWTASK); break;
    case VK_DELETE: OnTaskCommand(ID_DELETE); break;
    default: return -1;                 // default action
    }
    return -2;                          // handled
}

void CMainDlg::OnTreeButton()
{
    int index = m_Tree.GetExpandCollapseIndex();
    if (m_Tree.GetItemExpand(index))
        m_Tree.Collapse(index, TRUE);
    else
        m_Tree.Expand(index, TRUE, GetKeyState(VK_CONTROL) < 0);
}

void CMainDlg::OnTreeExpandAll()
{
    m_Tree.Expand(m_Tree.GetExpandCollapseIndex(), TRUE, TRUE);
}

void CMainDlg::OnTreeAutoExpand()
{
    m_Tree.Expand(m_Tree.GetExpandCollapseIndex(), TRUE, FALSE);
}

void CMainDlg::OnTreeResizeDoubleClick()
{
    m_Tree.MakeColumnOptimal(m_Tree.GetResizeColumn());
    m_Tree.RecalcHorizontalExtent();
}

void CMainDlg::OnTreeDoubleClick()
{
    StartEdit(m_Tree.GetCaretIndex(), m_Tree.GetCaretColumn());
}

void CMainDlg::OnTreeClickAgain()
{
    int index, col;
    if (m_Tree.GetClickAgainPos(&index, &col))
        StartEdit(index, col);
}

void CMainDlg::OnTreeValidateEdit()
{
    SaveEdit();
}
