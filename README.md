# SftTree/DLL Samples

C and C++/MFC sample projects for **SftTree/DLL 8.0**, a Win32 tree control with multiple columns (a tree grid) for applications written in C, C++ and MFC.

![SftTree/DLL with its parts labeled: row and column headers, expand/collapse buttons, tree lines, label, item and cell images, sort indicator, filter button, a splitter bar, column footers and merged cells](images/sfttree-dll.png)

**[Product page and free trial](https://softelvdm.com/Store/Product-Detail/Name/SftTree%20DLL%208%200?ProductId=3125)** · **[Documentation](https://softelvdm.com/Documentation/SftTree%20DLL%208%200)**

## What SftTree/DLL does

- Hierarchical items in multiple columns, with fixed or variable item height and multi-line cell text with word wrap
- Column headers and footers, row headers, resizable and reorderable columns, cell merging and a splitter bar
- Single and multiple selection, sorting, cell editing with Windows controls, and drag and drop within and outside the tree control
- Virtual mode for flat lists, owner-drawn cells and content windows
- GDI+ images (PNG, alpha-blended) and fully customizable images and tree lines
- Dark mode through `SftTree_SetDarkMode` (`SFTTREE_DARKMODE_AUTO` follows the Windows light/dark setting, the default is `SFTTREE_DARKMODE_OFF`), Windows High Contrast, Per-Monitor v2 DPI, and UI Automation for screen readers
- C and C++ with Visual Studio, with the MFC classes supplied as source code, for 64-bit, 32-bit and ARM64 applications on Windows 10 and later
- Applications you build with SftTree/DLL ship royalty-free, with only the DLL redistributed

## Samples

| Sample | C | MFC | Shows |
| --- | --- | --- | --- |
| CellEditing | [C/CellEditing](C/CellEditing) | [MFC/CellEditing](MFC/CellEditing) | Cell editing with an edit control and a combo box, with cell navigation and restricted cells |
| ContentWindows | — | [MFC/ContentWindows](MFC/ContentWindows) | Cells containing other windows: Windows Media Player, Internet Explorer and a dialog |
| ContextMenu | [C/ContextMenu](C/ContextMenu) | [MFC/ContextMenu](MFC/ContextMenu) | Context menus, sort indicators and dropdown/filter buttons |
| DragDrop | [C/DragDrop](C/DragDrop) | [MFC/DragDrop](MFC/DragDrop) | Drag and drop within and between tree controls |
| OLEDrag | — | [MFC/OLEDrag](MFC/OLEDrag) | OLE drag and drop within a tree control and with Windows Explorer |
| OwnerDraw | [C/OwnerDraw](C/OwnerDraw) | [MFC/OwnerDraw](MFC/OwnerDraw) | Owner-drawn cells and column headers |
| Speed | — | [MFC/Speed](MFC/Speed) | The performance when adding and deleting many items |
| TreeImages | [C/TreeImages](C/TreeImages) | [MFC/TreeImages](MFC/TreeImages) | Image types, progress bars, check boxes and radio buttons |
| TreeView | — | [MFC/TreeView](MFC/TreeView) | `CSftTree` and `CSftTreeSplit` in a view, used like MFC's `CTreeView` |
| Virtual | [C/Virtual](C/Virtual) | [MFC/Virtual](MFC/Virtual) | Virtual mode, showing a list of one million items |

The documentation's [Samples](https://softelvdm.com/Documentation/SftTree%20DLL%208%200/Topic/g_samples) topic has a page for each sample.

## Building the samples

1. Install SftTree/DLL from the [product page](https://softelvdm.com/Store/Product-Detail/Name/SftTree%20DLL%208%200?ProductId=3125); the free trial works. Setup installs the product in `C:\Program Files (x86)\Softelvdm\SftTree DLL 8.0`, where the sample projects find its `Include` and `Lib` folders, and installs the DLLs in the Windows system folder, so the samples run as built.
2. Open a sample's `.sln` file in Visual Studio 2022 or later and run it. Each project builds 32-bit (Win32) and 64-bit (x64) applications.

If the product is installed in another folder, set the `SftTreeDLLDir` environment variable to that folder, or change the default in `Directory.Build.props`.

## AI coding assistants

GitHub Copilot, Claude Code and other assistants that support remote MCP servers can search and read the SftTree/DLL documentation through `https://softelvdm.com/mcp` after you sign in once with a softelvdm.com account. The documentation is also published as [llms.txt](https://softelvdm.com/llms.txt).

## License

The sample code in this repository is available under the [MIT License](LICENSE), so you can copy it into your own applications. SftTree/DLL itself is commercial software, licensed under the [Softel vdm License Agreement](https://softelvdm.com/Purchase/License%20Agreement).
