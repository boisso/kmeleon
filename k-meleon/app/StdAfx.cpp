/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 *
 * The contents of this file are subject to the Netscape Public
 * License Version 1.1 (the "License"); you may not use this file
 * except in compliance with the License. You may obtain a copy of
 * the License at http://www.mozilla.org/NPL/
 *
 * Software distributed under the License is distributed on an "AS
 * IS" basis, WITHOUT WARRANTY OF ANY KIND, either express or
 * implied. See the License for the specific language governing
 * rights and limitations under the License.
 *
 * The Original Code is mozilla.org code.
 *
 * The Initial Developer of the Original Code is Netscape
 * Communications Corporation.  Portions created by Netscape are
 * Copyright (C) 1998 Netscape Communications Corporation. All
 * Rights Reserved.
 *
 * Contributor(s): 
 *   Chak Nanga <chak@netscape.com> 
 */

// stdafx.cpp : source file that includes just the standard includes
//	mozembed.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

#pragma comment(lib, "mozjs.lib")
#pragma comment(lib, "mozglue.lib")
// The glue library must match the CRT in use: the engine (xul.dll) is built
// with the dynamic CRT, so an /MD app needs the dynamic-CRT glue. Using the
// _staticruntime glue in an /MD build pulls in static-CRT objects and
// corrupts the heap (STATUS_HEAP_CORRUPTION) at the XPCOM boundary.
// _DLL is defined by MSVC exactly when /MD or /MDd is in effect.
#if defined(_DLL)
	#pragma comment(lib, "xpcomglue.lib")
#else
	#pragma comment(lib, "xpcomglue_staticruntime.lib")
#endif
// K-Meleon: the patched engine exports AutoJSAPI / danger::GetJSContext().
// Keep this last so the glue libraries above win for shared NS_* symbols.
#pragma comment(lib, "xul.lib")
