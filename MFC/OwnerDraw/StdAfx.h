/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions (including VB)

#include <afxole.h>

#include "SftTree.h"                     /* SftTree/DLL Header File */
#include "SftDarkMode.h"                 // Dark mode support

// If the following cause compile errors, you will have to update your
// Microsoft Windows Platform SDK, as these files are fairly recent for
// Windows Themes support.
// If you're using an older version you may have to use #include <vssym32.h> instead of #include <tmschema.h>
#include <uxtheme.h>
//#include <tmschema.h>                    /* Theme support - XP */
//#include <vssym32.h>                       /* Theme support */
#pragma comment(lib, "uxtheme.lib")

