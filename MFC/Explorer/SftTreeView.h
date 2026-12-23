/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

// Views that are a tree control, in the same way as MFC's CTreeView is a TreeView control.
// The control's notifications are reflected to the view, so its message map handles them with ON_CONTROL_REFLECT.

#define SFTTREEVIEW_STYLE   (SFTTREESTYLE_NOTIFY | SFTTREESTYLE_LEFTBUTTONONLY | SFTTREESTYLE_SCROLL | WS_HSCROLL | WS_VSCROLL | WS_VISIBLE | WS_CHILD)

class CSftTreeView : public CCtrlView
{
    DECLARE_DYNCREATE(CSftTreeView)

public:
    CSftTreeView(DWORD style = SFTTREEVIEW_STYLE) : CCtrlView(_T(SFTTREE_CLASS), style) { }
    CSftTree& GetTreeCtrl() const { return *(CSftTree*) this; }
};

class CSftTreeSplitView : public CCtrlView
{
    DECLARE_DYNCREATE(CSftTreeSplitView)

public:
    CSftTreeSplitView(DWORD style = SFTTREEVIEW_STYLE) : CCtrlView(_T(SFTTREESPLIT_CLASS), style) { }
    CSftTreeSplit& GetTreeCtrl() const { return *(CSftTreeSplit*) this; }
};
