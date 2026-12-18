// HIDIOWINCDlg.h : header file
//

#pragma once
#include "USBHIDIO.h"

#define TIMER_PERIOD 10			// ms

// CHIDIOWINCDlg dialog
class CHIDIOWINCDlg : public CDialog
{
// Construction
public:
	CHIDIOWINCDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	enum { IDD = IDD_HIDIOWINC_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

public:
	HIDPacketStruct  TxPacket;
	HIDPacketStruct  RxPacket;
	afx_msg void OnBnClickedButtonOpen();
	afx_msg void OnDestroy();
	char str[256];

	afx_msg void OnBnClickedCheckLedP10();
	afx_msg void OnBnClickedCheckLedP11();
	afx_msg void OnBnClickedCheckLedP12();
	afx_msg void OnBnClickedCheckLedP13();
	afx_msg void OnBnClickedCheckLedP14();
	afx_msg void OnBnClickedCheckLedP15();
	afx_msg void OnBnClickedCheckLedP16();
	afx_msg void OnBnClickedCheckLedP17();
	int CheckIfOpen(void);
	int UpdateDIPSW(void);
	afx_msg void OnTimer(UINT_PTR nIDEvent);
public:
	int UpdateLED(void);
};
