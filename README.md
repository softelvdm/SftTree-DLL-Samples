# SftTree/DLL Samples

C and C++/MFC sample projects for **SftTree/DLL 8.0**, a Win32 tree control with multiple columns (a tree grid) for applications written in C, C++ and MFC.

![Three SftTree/DLL samples: DemoSample, a task list with check boxes and progress bars; ProjectPlan, with an owner-drawn timeline; and Dashboard in dark mode, with charts, sliders and combo boxes in its cells](images/sfttree-dll.png)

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
| DemoSample | [C/DemoSample](C/DemoSample) | [MFC/DemoSample](MFC/DemoSample) | A task list with columns, check boxes, pictures, progress bars, a column footer and sorting, with options for the look of the tree control |
| EventViewer | [C/EventViewer](C/EventViewer) | [MFC/EventViewer](MFC/EventViewer) | The notifications of a tree control and their data, with drag and drop, cell editing and an item that refuses to expand |
| ProjectPlan | [C/ProjectPlan](C/ProjectPlan) | [MFC/ProjectPlan](MFC/ProjectPlan) | An owner-drawn timeline, cell editing with an edit control and a combo box, drag and drop of several items and a context menu |
| LogViewer | [C/LogViewer](C/LogViewer) | [MFC/LogViewer](MFC/LogViewer) | One million records in virtual mode, in a split tree control with filters in the column headers, a search and scroll tips |
| Explorer | — | [MFC/Explorer](MFC/Explorer) | Folders and files in a view based on `CSftTree`, similar to MFC's `CTreeView`, with OLE drag and drop and the clipboard to and from other programs |
| Dashboard | — | [MFC/Dashboard](MFC/Dashboard) | Content windows: charts, sliders, combo boxes and a dialog in the cells of a tree control |

All samples follow the Windows dark mode and high contrast settings and the scaling of the monitor they are on, and all of them can be used with the keyboard alone.

The documentation's [Samples](https://softelvdm.com/Documentation/SftTree%20DLL%208%200/Topic/g_samples) topic has a page for each sample.

## Building the samples

1. Install SftTree/DLL from the [product page](https://softelvdm.com/Store/Product-Detail/Name/SftTree%20DLL%208%200?ProductId=3125); the free trial works. Setup installs the product in `C:\Program Files (x86)\Softelvdm\SftTree DLL 8.0`, where the sample projects find its `Include` and `Lib` folders, and installs the DLLs in the Windows system folder, so the samples run as built.
2. Open a sample's `.sln` file in Visual Studio 2022 or later and run it. Each project builds 32-bit (Win32) and 64-bit (x64) applications.

If the product is installed in another folder, set the `SftTreeDLLDir` environment variable to that folder, or change the default in `Directory.Build.props`.

## AI coding assistants

GitHub Copilot, Claude Code and other assistants that support remote MCP servers can search and read the SftTree/DLL documentation through `https://softelvdm.com/mcp` after you sign in once with a softelvdm.com account. The documentation is also published as [llms.txt](https://softelvdm.com/llms.txt).

## License

The sample code in this repository is available under the [MIT License](LICENSE), so you can copy it into your own applications. SftTree/DLL itself is commercial software, licensed under the [Softel vdm License Agreement](https://softelvdm.com/Purchase/License%20Agreement).
