/****************************************************************************/
/* SftTree/DLL 8.0 - Tree Control for C/C++                                 */
/* Copyright (C) 1995, 2026  Softel vdm, Inc. All Rights Reserved.          */
/****************************************************************************/

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxcmn.h>         // MFC support for Windows common controls
#include <afxtempl.h>       // MFC support for CArray
#include <math.h>

#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#include "SftDarkMode.h"                /* Dark mode support (declarations, must be before SftTree.h) */
#include "SftTree.h"                    /* SftTree/DLL Header File */
