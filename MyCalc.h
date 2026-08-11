#pragma once

#include "targetver.h"
#include <afxwin.h>
#include "resource.h"

class CMyCalcApp : public CWinApp {
public:
	CMyCalcApp();
	virtual BOOL InitInstance();
	DECLARE_MESSAGE_MAP()
};

extern CMyCalcApp theApp;
