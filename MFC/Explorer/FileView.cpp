/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include "stdafx.h"
#include "resource.h"
#include "ExplorerDoc.h"
#include "SftTreeView.h"
#include "FileView.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

#define WM_APP_COPY     (WM_APP + 1)

enum { COL_NAME, COL_SIZE, COL_TYPE, COL_MODIFIED, COLUMNS };

/////////////////////////////////////////////////////////////////////////////
// CFileView

IMPLEMENT_DYNCREATE(CFileView, CSftTreeView)

BEGIN_MESSAGE_MAP(CFileView, CSftTreeView)
    ON_WM_CREATE()
    ON_WM_CONTEXTMENU()
    ON_MESSAGE(WM_APP_COPY, OnAppCopy)
    ON_COMMAND(ID_OPENITEM, OnOpenItem)
    ON_COMMAND(ID_SHOWINEXPLORER, OnShowInExplorer)
    ON_COMMAND(ID_REFRESH, OnRefresh)
    ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
    ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
    ON_UPDATE_COMMAND_UI(ID_OPENITEM, OnUpdateItemCommand)
    ON_UPDATE_COMMAND_UI(ID_SHOWINEXPLORER, OnUpdateItemCommand)
    ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateItemCommand)
    ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
    ON_SFTTREEN_LBUTTONDOWN_BUTTON_REFLECT(OnTreeButton)
    ON_SFTTREEN_LBUTTONDBLCLK_BUTTON_REFLECT(OnTreeButton)
    ON_SFTTREEN_LBUTTONDBLCLK_TEXT_REFLECT(OnOpenItem)   // sent for the Enter key as well
    ON_SFTTREEN_LBUTTONDBLCLK_ITEM_REFLECT(OnOpenItem)
    ON_SFTTREEN_EXPANDALL_REFLECT(OnTreeExpand)
    ON_SFTTREEN_AUTOEXPANDING_REFLECT(OnTreeExpand)
    ON_SFTTREEN_SELCHANGE_REFLECT(OnTreeSelChange)
    ON_SFTTREEN_LBUTTONDOWN_COLUMN_HEADER_REFLECT(OnTreeHeader)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMN_HEADER_REFLECT(OnTreeHeader)
    ON_SFTTREEN_LBUTTONDBLCLK_COLUMNRES_REFLECT(OnTreeResizeDoubleClick)
    ON_SFTTREEN_BEGINDRAG_REFLECT(OnTreeBeginDrag)
    ON_CONTROL_REFLECT(SFTTREEN_DPI_CHANGED, OnTreeDpiChanged)
END_MESSAGE_MAP()

CFileView::CFileView() : CSftTreeView(SFTTREEVIEW_STYLE | SFTTREESTYLE_MULTIPLESEL | SFTTREESTYLE_DRAGDROP)
{
}

BOOL CFileView::PreCreateWindow(CREATESTRUCT& cs)
{
    BOOL fResult = CSftTreeView::PreCreateWindow(cs);
    cs.style &= ~WS_BORDER;
    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
    return fResult;
}

/////////////////////////////////////////////////////////////////////////////
// Items

// The tree control calls this for every item that is deleted.
static void CALLBACK DeleteItemData(HWND hwndTree, int index, SFTTREE_DWORD_PTR itemData, SFTTREE_DWORD_PTR userData)
{
    delete (FILEITEM*) itemData;
}

// Returns the item itself if it is a folder, otherwise the folder it is in.
int CFileView::FolderOf(int index) const
{
    return GetItem(index)->fFolder ? index : GetTreeCtrl().GetParent(index);
}

int CFileView::FindFolder(LPCTSTR lpszPath) const
{
    int index;
    for (index = GetTreeCtrl().GetCount() - 1; index >= 0; --index)
        if (GetItem(index)->fFolder && GetItem(index)->strPath.CompareNoCase(lpszPath) == 0)
            break;
    return index;
}

void CFileView::SelectOnly(int index)
{
    CSftTree& tree = GetTreeCtrl();
    tree.SelItemRange(FALSE, 0, tree.GetCount() - 1);
    tree.SetSel(index, TRUE);
    tree.SetCaretIndex(index);
    tree.MakeRowVisible(index);
    OnTreeSelChange();
}

// Returns the index of an item's icon in the image list, and what Windows calls this type of file.
int CFileView::GetImage(const CString& strPath, DWORD attributes, CString& strType)
{
    SHFILEINFO info = { 0 };
    UINT flags = SHGFI_SYSICONINDEX | SHGFI_TYPENAME;
    int image = -1;

    // most icons depend on the extension only, so there is no need to read the file
    LPCTSTR lpszExtension = PathFindExtension(strPath);
    if (!(attributes & FILE_ATTRIBUTE_DIRECTORY) && lstrcmpi(lpszExtension, _T(".exe")) && lstrcmpi(lpszExtension, _T(".lnk")) && lstrcmpi(lpszExtension, _T(".ico")))
        flags |= SHGFI_USEFILEATTRIBUTES;
    SHGetFileInfo(strPath, attributes, &info, sizeof(info), flags);
    strType = info.szTypeName;

    if (!m_ImageOf.Lookup(info.iIcon, image)) {
        CComPtr<IShellItemImageFactory> pFactory;
        SIZE size;
        HBITMAP hBitmap;
        ImageList_GetIconSize(m_Images, (int*) &size.cx, (int*) &size.cy);
        if (SUCCEEDED(SHCreateItemFromParsingName(strPath, NULL, IID_PPV_ARGS(&pFactory))) && SUCCEEDED(pFactory->GetImage(size, SIIGBF_ICONONLY, &hBitmap))) {
            image = ImageList_Add(m_Images, hBitmap, NULL);
            ::DeleteObject(hBitmap);
            m_ImageOf[info.iIcon] = image;
        }
    }
    return image;
}

void CFileView::SetImage(int index, int image)
{
    SFT_PICTURE picture;
    Sft_InitPicture(&picture);
    if (image >= 0)
        Sft_SetPictureImageList(&picture, m_Images, (short) image, (short) image);
    GetTreeCtrl().SetItemPicture(index, &picture);
}

int CFileView::AddItem(int index, int level, LPCTSTR lpszName, FILEITEM* pItem, DWORD attributes)
{
    CSftTree& tree = GetTreeCtrl();
    CString strType;
    TCHAR szSize[40];

    int image = GetImage(pItem->strPath, attributes, strType);
    index = tree.InsertString(index, lpszName);
    tree.SetItemLevel(index, level);
    tree.SetItemData(index, (SFTTREE_DWORD_PTR) pItem);
    SetImage(index, image);
    tree.SetText(index, COL_TYPE, strType);
    if (pItem->modified.dwHighDateTime)
        tree.SetText(index, COL_MODIFIED, CTime(pItem->modified).Format(_T("%x  %H:%M")));
    if (pItem->fFolder)
        tree.SetItemExpandable(index, TRUE);    // its files are read when it is expanded
    else
        tree.SetText(index, COL_SIZE, StrFormatByteSize(pItem->size, szSize, 40));
    return index;
}

void CFileView::AddRoot(LPCTSTR lpszPath)
{
    FILEITEM* pItem = new FILEITEM;
    SHFILEINFO info = { 0 };

    pItem->strPath = lpszPath;
    pItem->fFolder = TRUE;
    pItem->size = 0;
    memset(&pItem->modified, 0, sizeof(pItem->modified));
    SHGetFileInfo(lpszPath, 0, &info, sizeof(info), SHGFI_DISPLAYNAME);
    AddItem(-1, 0, info.szDisplayName[0] ? info.szDisplayName : lpszPath, pItem, FILE_ATTRIBUTE_DIRECTORY);
}

// Reads the files of a folder, again if it already has some, and expands it.
void CFileView::ReadFolder(int index)
{
    CSftTree& tree = GetTreeCtrl();
    CString strPath = GetItem(index)->strPath;
    int level = tree.GetItemLevel(index) + 1, next = index + 1;
    WIN32_FIND_DATA data;
    CWaitCursor wait;

    if (strPath.Right(1) != _T("\\"))
        strPath += _T("\\");
    HANDLE hFind = FindFirstFileEx(strPath + _T("*"), FindExInfoBasic, &data, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
    DWORD error = hFind == INVALID_HANDLE_VALUE ? GetLastError() : 0;

    tree.SetRedraw(FALSE);
    tree.SetItemExpandable(index, FALSE);       // deletes the items it has
    if (error) {
        LPTSTR lpszError = NULL;
        FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_MAX_WIDTH_MASK, NULL, error, 0, (LPTSTR) &lpszError, 0, NULL);
        tree.SetText(index, COL_TYPE, lpszError ? lpszError : _T("This folder can't be read."));
        LocalFree(lpszError);
        tree.SetItemExpandable(index, TRUE);    // so it can be tried again
    } else {
        tree.SetItemExpandable(index, TRUE);
        tree.Expand(index, TRUE, FALSE);
        do {
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) || lstrcmp(data.cFileName, _T(".")) == 0 || lstrcmp(data.cFileName, _T("..")) == 0)
                continue;
            FILEITEM* pItem = new FILEITEM;
            pItem->strPath = strPath + data.cFileName;
            pItem->fFolder = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            pItem->size = ((ULONGLONG) data.nFileSizeHigh << 32) | data.nFileSizeLow;
            pItem->modified = data.ftLastWriteTime;
            AddItem(next++, level, data.cFileName, pItem, data.dwFileAttributes);
        } while (FindNextFile(hFind, &data));
        FindClose(hFind);
        if (next == index + 1)
            tree.SetItemExpandable(index, FALSE);
        else
            SortFolder(index);
    }
    tree.SetRedraw(TRUE);
    tree.Invalidate();
}

void CFileView::ExpandFolder(int index)
{
    CSftTree& tree = GetTreeCtrl();
    if (GetItem(index)->fFolder && !tree.GetItemExpand(index)) {
        if (tree.GetDependentCount(index, FALSE) == 0)
            ReadFolder(index);
        else
            tree.Expand(index, TRUE, FALSE);
    }
}

/////////////////////////////////////////////////////////////////////////////
// Sort Order

static int g_sortCol = COL_NAME;
static BOOL g_fAscending = TRUE;

static int CALLBACK CompareItems(HWND hwndTree, LPCTSTR lpszText1, LPCTSTR lpszText2, SFTTREE_DWORD_PTR data1, SFTTREE_DWORD_PTR data2)
{
    FILEITEM* pItem1 = (FILEITEM*) data1;
    FILEITEM* pItem2 = (FILEITEM*) data2;
    int diff = 0;

    if (pItem1->fFolder != pItem2->fFolder)
        return pItem1->fFolder ? -1 : 1;        // folders always come first
    switch (g_sortCol) {
    case COL_SIZE: diff = pItem1->size < pItem2->size ? -1 : pItem1->size > pItem2->size; break;
    case COL_TYPE: diff = lstrcmpi(lpszText1, lpszText2); break;
    case COL_MODIFIED: diff = CompareFileTime(&pItem1->modified, &pItem2->modified); break;
    }
    if (diff == 0)
        diff = StrCmpLogicalW(pItem1->strPath, pItem2->strPath);
    return g_fAscending ? diff : -diff;
}

// SortDependents sorts one level, so it is called for every folder that was read.
void CFileView::SortFolder(int index)
{
    CSftTree& tree = GetTreeCtrl();
    int child = tree.GetDependent(index, SFTTREE_DEPENDENT_FIRST);

    if (child < 0)
        return;
    tree.SortDependents(index, g_sortCol, CompareItems);
    for ( ; child >= 0; child = tree.GetSibling(child, SFTTREE_SIBLING_NEXT))
        SortFolder(child);
}

void CFileView::OnTreeHeader()
{
    CSftTree& tree = GetTreeCtrl();
    CArray<FILEITEM*> items;
    int index;

    tree.SetHeaderButton(-1);           // the button isn't pressed any more
    if (tree.GetCount() == 0 || !tree.GetSortColumn1(g_sortCol, g_fAscending))
        return;

    // sorting drops the selection, so the same items are selected again afterwards
    GetSelectedItems(items);
    FILEITEM* pCurrent = GetItem(tree.GetCaretIndex());
    tree.SetRedraw(FALSE);
    for (index = 0; index >= 0; index = tree.GetSibling(index, SFTTREE_SIBLING_NEXT))
        SortFolder(index);
    tree.SelItemRange(FALSE, 0, tree.GetCount() - 1);
    for (index = 0; index < tree.GetCount(); ++index) {
        FILEITEM* pItem = GetItem(index);
        for (int i = 0; i < items.GetCount(); ++i)
            if (items[i] == pItem)
                tree.SetSel(index, TRUE);
        if (pItem == pCurrent) {
            tree.SetCaretIndex(index);
            tree.MakeRowVisible(index);
        }
    }
    tree.SetRedraw(TRUE);
    tree.Invalidate();
}

/////////////////////////////////////////////////////////////////////////////
// Commands

// Returns the selected items without those in a selected folder.
void CFileView::GetSelectedItems(CArray<FILEITEM*>& items) const
{
    CSftTree& tree = GetTreeCtrl();
    for (int index = 0; index < tree.GetCount(); ++index)
        if (tree.GetSel(index) > 0) {
            items.Add(GetItem(index));
            index += tree.GetDependentCount(index, TRUE);
        }
}

// Returns the selected files and folders as the data object that File Explorer uses for dragging and copying.
BOOL CFileView::GetSelectedData(IDataObject** ppData) const
{
    CArray<FILEITEM*> items;
    CArray<PIDLIST_ABSOLUTE> ids;
    CComPtr<IShellItemArray> pItems;
    int i;

    GetSelectedItems(items);
    for (i = 0; i < items.GetCount(); ++i) {
        PIDLIST_ABSOLUTE id = ILCreateFromPath(items[i]->strPath);
        if (id)
            ids.Add(id);
    }
    if (ids.GetCount() > 0)
        SHCreateShellItemArrayFromIDLists((UINT) ids.GetCount(), (PCIDLIST_ABSOLUTE_ARRAY) ids.GetData(), &pItems);
    for (i = 0; i < ids.GetCount(); ++i)
        ILFree(ids[i]);
    return pItems && SUCCEEDED(pItems->BindToHandler(NULL, BHID_DataObject, IID_PPV_ARGS(ppData)));
}

// Windows copies the files, asks before it replaces any, and shows the progress. Copying can be undone in File Explorer.
void CFileView::CopyTo(IUnknown* pItems, const CString& strFolder)
{
    CComPtr<IFileOperation> pOperation;
    CComPtr<IShellItem> pFolder;

    if (FAILED(pOperation.CoCreateInstance(CLSID_FileOperation)) || FAILED(SHCreateItemFromParsingName(strFolder, NULL, IID_PPV_ARGS(&pFolder))))
        return;
    pOperation->SetOperationFlags(FOF_ALLOWUNDO | FOF_NOCONFIRMMKDIR);
    pOperation->SetOwnerWindow(AfxGetMainWnd()->m_hWnd);
    if (SUCCEEDED(pOperation->CopyItems(pItems, pFolder)))
        pOperation->PerformOperations();

    int index = FindFolder(strFolder);
    if (index >= 0) {
        ReadFolder(index);
        SelectOnly(index);
    }
}

void CFileView::OnOpenItem()
{
    CSftTree& tree = GetTreeCtrl();
    int index = tree.GetCaretIndex();

    if (tree.GetCount() == 0)
        return;
    if (!GetItem(index)->fFolder)
        ShellExecute(AfxGetMainWnd()->m_hWnd, NULL, GetItem(index)->strPath, NULL, NULL, SW_SHOWNORMAL);
    else if (tree.GetItemExpand(index))
        tree.Collapse(index, TRUE);
    else
        ExpandFolder(index);
}

void CFileView::OnShowInExplorer()
{
    PIDLIST_ABSOLUTE id = ILCreateFromPath(GetItem(GetTreeCtrl().GetCaretIndex())->strPath);
    if (id) {
        SHOpenFolderAndSelectItems(id, 0, NULL, 0);
        ILFree(id);
    }
}

// Reads the current folder again.
void CFileView::OnRefresh()
{
    if (GetTreeCtrl().GetCount() > 0) {
        int index = FolderOf(GetTreeCtrl().GetCaretIndex());
        ReadFolder(index);
        SelectOnly(index);
    }
}

void CFileView::OnEditCopy()
{
    CComPtr<IDataObject> pData;
    if (GetSelectedData(&pData) && SUCCEEDED(OleSetClipboard(pData)))
        OleFlushClipboard();            // stays there when the application ends
}

void CFileView::OnEditPaste()
{
    CComPtr<IDataObject> pData;
    if (GetTreeCtrl().GetCount() > 0 && SUCCEEDED(OleGetClipboard(&pData)))
        CopyTo(pData, GetItem(FolderOf(GetTreeCtrl().GetCaretIndex()))->strPath);
}

void CFileView::OnUpdateItemCommand(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(GetTreeCtrl().GetSelCount() > 0);
}

void CFileView::OnUpdateEditPaste(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(GetTreeCtrl().GetCount() > 0 && IsClipboardFormatAvailable(CF_HDROP));
}

// The menu opens at the mouse pointer, or below the current item when it was opened with the keyboard.
void CFileView::OnContextMenu(CWnd* pWnd, CPoint pt)
{
    CSftTree& tree = GetTreeCtrl();
    CMenu menu;
    CRect rect;

    if (pt.x == -1 && pt.y == -1) {
        pt = CPoint(0, 0);
        tree.MakeRowVisible(tree.GetCaretIndex());
        if (tree.GetDisplayCellRect(tree.GetCaretIndex(), COL_NAME, TRUE, &rect, NULL))
            pt = CPoint(rect.left, rect.bottom);
        ClientToScreen(&pt);
    } else {
        CPoint ptTree = pt;
        ScreenToClient(&ptTree);
        int index = tree.CalcIndexFromPointEx(&ptTree);
        if (index >= 0 && index < tree.GetCount()) {
            if (tree.GetSel(index) > 0)
                tree.SetCaretIndex(index);
            else
                SelectOnly(index);
        }
    }
    menu.LoadMenu(IDR_CONTEXT);
    menu.GetSubMenu(0)->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, AfxGetMainWnd());
}

/////////////////////////////////////////////////////////////////////////////
// Drag and Drop

// Windows runs the drag and drop operation instead of the tree control, so files can go to any application.
void CFileView::OnTreeBeginDrag()
{
    CComPtr<IDataObject> pData;
    DWORD effect;

    SendMessage(WM_CANCELMODE);         // ends the tree control's own drag and drop
    if (GetSelectedData(&pData))
        SHDoDragDrop(m_hWnd, pData, NULL, DROPEFFECT_COPY, &effect);
}

// Files dropped on a file go into the folder it is in.
int CFileView::GetDropFolder(CPoint pt) const
{
    int index = GetTreeCtrl().CalcIndexFromPointEx(&pt);
    return index >= 0 && index < GetTreeCtrl().GetCount() ? FolderOf(index) : -1;
}

void CFileView::SetDropFolder(int index)
{
    CSftTree& tree = GetTreeCtrl();

    if (index == tree.GetDropHighlight())
        return;
    tree.SetDropHighlight(index, TRUE);
    if (index >= 0 && !tree.GetItemExpand(index))
        tree.StartAutoExpandTimer(index, FALSE, 700);
    else
        tree.StopAutoExpandTimer();
}

// The drop target helper shows the picture of what is dragged while it is over this window.
DROPEFFECT CFileView::OnDragEnter(COleDataObject* pDataObject, DWORD keyState, CPoint pt)
{
    DROPEFFECT effect = OnDragOver(pDataObject, keyState, pt);
    ClientToScreen(&pt);
    if (m_pDropHelper)
        m_pDropHelper->DragEnter(m_hWnd, pDataObject->GetIDataObject(FALSE), &pt, effect);
    return effect;
}

DROPEFFECT CFileView::OnDragOver(COleDataObject* pDataObject, DWORD keyState, CPoint pt)
{
    int index = pDataObject->IsDataAvailable(CF_HDROP) ? GetDropFolder(pt) : -1;
    DROPEFFECT effect = index >= 0 ? DROPEFFECT_COPY : DROPEFFECT_NONE;

    SetDropFolder(index);
    ClientToScreen(&pt);
    if (m_pDropHelper)
        m_pDropHelper->DragOver(&pt, effect);
    return effect;
}

void CFileView::OnDragLeave()
{
    SetDropFolder(-1);
    if (m_pDropHelper)
        m_pDropHelper->DragLeave();
}

// Copies the files after this function returns, so the application they come from doesn't have to wait.
BOOL CFileView::OnDrop(COleDataObject* pDataObject, DROPEFFECT effect, CPoint pt)
{
    int index = GetDropFolder(pt);

    SetDropFolder(-1);
    ClientToScreen(&pt);
    if (m_pDropHelper)
        m_pDropHelper->Drop(pDataObject->GetIDataObject(FALSE), &pt, effect);
    m_pDropped.Release();
    if (index < 0 || FAILED(SHCreateShellItemArrayFromDataObject(pDataObject->GetIDataObject(FALSE), IID_PPV_ARGS(&m_pDropped))))
        return FALSE;
    m_strDropFolder = GetItem(index)->strPath;
    PostMessage(WM_APP_COPY);
    return TRUE;
}

LRESULT CFileView::OnAppCopy(WPARAM wParam, LPARAM lParam)
{
    CComPtr<IShellItemArray> pItems;
    pItems.Attach(m_pDropped.Detach());
    if (pItems)
        CopyTo(pItems, m_strDropFolder);
    return 0;
}

/////////////////////////////////////////////////////////////////////////////
// Tree Control

int CFileView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    static SFTTREE_COLUMN columns[COLUMNS] = {
        { 300, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Name") },
        { 80, ES_RIGHT | SFTTREE_TOOLTIP, ES_RIGHT | SFTTREE_HEADER_UP, _T("Size") },
        { 180, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Type") },
        { 130, ES_LEFT | SFTTREE_TOOLTIP, ES_LEFT | SFTTREE_HEADER_UP, _T("Modified") },
    };
    SFTTREE_DELETEPARM deleteParm = { DeleteItemData, 0 };
    CSftTree& tree = GetTreeCtrl();

    if (CSftTreeView::OnCreate(lpCreateStruct) == -1)
        return -1;

    tree.SetPixelScaling(SFTTREE_PIXELSCALING_STRETCH);
    tree.SetAccessibleName(_T("Folders and files"));
    LoadFont();
    tree.SetColumns(COLUMNS, columns);
    for (int i = 0; i < COLUMNS; ++i)
        tree.SetHeader(i, columns[i].lpszTitle);
    tree.SetShowHeader(TRUE);
    tree.SetShowHeaderButtons(TRUE);
    tree.SetShowFooter(TRUE);
    tree.SetReorderColumns(TRUE);
    tree.EnableSortIndicators(TRUE, TRUE);
    tree.SetSortIndicator(g_sortCol, g_fAscending ? SFTTREE_SORT_ASC : SFTTREE_SORT_DESC);
    tree.SetOpenEnded(TRUE);
    tree.SetTreeLineStyle(SFTTREE_TREELINE_AUTOMATIC0);
    tree.SetButtons(SFTTREE_BUTTON_AUTOMATIC3);
    tree.SetShowButtons(TRUE);
    tree.SetShowButton0(TRUE);
    tree.SetShowTruncated(TRUE);
    tree.SetSelectionStyle(SFTTREE_SELECTION_CELLS | SFTTREE_SELECTION_OUTLINE);
    tree.SetSelectionArea(SFTTREE_SELECTIONAREA_ALL);
    tree.SetUpdateCaretExpandCollapse(FALSE);
    tree.SetDragType(SFTTREE_DRAG_PIXELIMM2);
    tree.SetDragBitmaps(TRUE);
    tree.SetDropHighlightStyle(SFTTREE_DROPHIGHLIGHT_ONTOP);
    tree.SetDarkMode(SFTTREE_DARKMODE_AUTO);
    tree.SetHighContrastMode(SFTTREE_HIGHCONTRAST_AUTO);
    tree.SetDeleteCallback(&deleteParm);
    m_dropTarget.Register(this);
    m_pDropHelper.CoCreateInstance(CLSID_DragDropHelper);
    return 0;
}

// Fills the tree control with the document's folder, or with the folders and drives of this PC.
void CFileView::OnInitialUpdate()
{
    static const KNOWNFOLDERID folders[] = { FOLDERID_Desktop, FOLDERID_Documents, FOLDERID_Downloads, FOLDERID_Pictures };
    CSftTree& tree = GetTreeCtrl();

    CSftTreeView::OnInitialUpdate();
    tree.SetRedraw(FALSE);
    tree.ResetContent();
    if (!GetDocument()->m_strFolder.IsEmpty()) {
        AddRoot(GetDocument()->m_strFolder);
        ReadFolder(0);
    } else {
        for (int i = 0; i < _countof(folders); ++i) {
            CComHeapPtr<WCHAR> pPath;
            if (SUCCEEDED(SHGetKnownFolderPath(folders[i], 0, NULL, &pPath)))
                AddRoot(CString(pPath));
        }
        DWORD drives = GetLogicalDrives();
        for (TCHAR letter = 'A'; letter <= 'Z'; ++letter)
            if (drives & (1 << (letter - 'A')))
                AddRoot(CString(letter) + _T(":\\"));
    }
    SelectOnly(0);
    tree.RecalcHorizontalExtent();
    tree.SetRedraw(TRUE);
    tree.Invalidate();
}

// Sets the font Windows uses for icons and lists, and an image list, both in the size for the monitor.
void CFileView::LoadFont()
{
    CSftTree& tree = GetTreeCtrl();
    SFT_PICTURE pictures[3];
    LOGFONT lf;
    CFont font;
    CWindowDC dc(NULL);
    int size = MulDiv(16, tree.GetDPI(), 96);

    SystemParametersInfo(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, 0);
    lf.lfHeight = MulDiv(lf.lfHeight, tree.GetDPI(), dc.GetDeviceCaps(LOGPIXELSY));
    font.CreateFontIndirect(&lf);
    tree.SetFont(&font);
    m_Font.DeleteObject();
    m_Font.Attach(font.Detach());

    m_ImageOf.RemoveAll();
    m_Images.Create(size, size, ILC_COLOR32, 50, 50);
    for (int i = 0; i < 3; ++i) {
        Sft_InitPicture(&pictures[i]);
        Sft_SetPictureSizeOnly(&pictures[i], size, size);
    }
    tree.SetPictures(pictures);         // every item has a picture of this size
}

void CFileView::OnTreeDpiChanged()
{
    CImageList oldImages;               // used by the items until they have their new pictures
    CString strType;

    oldImages.Attach(m_Images.Detach());
    LoadFont();
    for (int index = 0; index < GetTreeCtrl().GetCount(); ++index)
        SetImage(index, GetImage(GetItem(index)->strPath, GetItem(index)->fFolder ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL, strType));
}

void CFileView::OnTreeButton()
{
    CSftTree& tree = GetTreeCtrl();
    int index = tree.GetExpandCollapseIndex();
    if (tree.GetItemExpand(index))
        tree.Collapse(index, TRUE);
    else
        ExpandFolder(index);
}

void CFileView::OnTreeExpand()
{
    ExpandFolder(GetTreeCtrl().GetExpandCollapseIndex());
}

// The footer shows how many items are selected and how large the files are.
void CFileView::OnTreeSelChange()
{
    CSftTree& tree = GetTreeCtrl();
    ULONGLONG size = 0;
    CString strText;
    TCHAR szSize[40];

    for (int index = 0; index < tree.GetCount(); ++index)
        if (tree.GetSel(index) > 0)
            size += GetItem(index)->size;
    strText.Format(_T("%d selected"), tree.GetSelCount());
    if (size > 0)
        strText += CString(_T(", ")) + StrFormatByteSize(size, szSize, 40);
    tree.SetFooter(COL_NAME, strText);
}

void CFileView::OnTreeResizeDoubleClick()
{
    GetTreeCtrl().MakeColumnOptimal(GetTreeCtrl().GetResizeColumn());
    GetTreeCtrl().RecalcHorizontalExtent();
}
