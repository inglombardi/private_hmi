// HIDIOWINC.h : main header file for the PROJECT_NAME application
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CHIDIOWINCApp:
// See HIDIOWINC.cpp for the implementation of this class
//

class CHIDIOWINCApp : public CWinApp
{
public:
	CHIDIOWINCApp();

// Overrides
	public:
	virtual BOOL InitInstance();

// Implementation

	DECLARE_MESSAGE_MAP()
};

extern CHIDIOWINCApp theApp;