// HIDIOWINCDlg.cpp : implementation file
//

#include "stdafx.h"
#include "HIDIOWINC.h"
#include "HIDIOWINCDlg.h"
#include "USBHIDIO.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Version 0.1 Orginal
// Version 1.2 10/6/2020 - Change  ScanForHIDDevice() to check for the page usage type = Vendor defined.




CUSBHIDIO CUsb;			// The Device Class (defined in USBHIDIO.h)


// CHIDIOWINCDlg dialog


CHIDIOWINCDlg::CHIDIOWINCDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CHIDIOWINCDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CHIDIOWINCDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CHIDIOWINCDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(ID_BUTTON_OPEN, &CHIDIOWINCDlg::OnBnClickedButtonOpen)
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_CHECK_LED_P10, &CHIDIOWINCDlg::OnBnClickedCheckLedP10)
	ON_BN_CLICKED(IDC_CHECK_LED_P11, &CHIDIOWINCDlg::OnBnClickedCheckLedP11)
	ON_BN_CLICKED(IDC_CHECK_LED_P12, &CHIDIOWINCDlg::OnBnClickedCheckLedP12)
	ON_BN_CLICKED(IDC_CHECK_LED_P13, &CHIDIOWINCDlg::OnBnClickedCheckLedP13)
	ON_BN_CLICKED(IDC_CHECK_LED_P14, &CHIDIOWINCDlg::OnBnClickedCheckLedP14)
	ON_BN_CLICKED(IDC_CHECK_LED_P15, &CHIDIOWINCDlg::OnBnClickedCheckLedP15)
	ON_BN_CLICKED(IDC_CHECK_LED_P16, &CHIDIOWINCDlg::OnBnClickedCheckLedP16)
	ON_BN_CLICKED(IDC_CHECK_LED_P17, &CHIDIOWINCDlg::OnBnClickedCheckLedP17)
	ON_WM_TIMER()
END_MESSAGE_MAP()


// CHIDIOWINCDlg message handlers

BOOL CHIDIOWINCDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CHIDIOWINCDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CHIDIOWINCDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}




// Opens or closed the device
void CHIDIOWINCDlg::OnBnClickedButtonOpen()
{
	GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("");	// clear the error window

	if(CUsb.IsOpen()) {		// if device is open, then close it
		KillTimer(ID_MAIN_TIMER); 
		CUsb.CloseDevice();
		GetDlgItem(ID_BUTTON_OPEN)->SetWindowTextA("Open");
		
		GetDlgItem(IDC_STATIC_DEVICE)->SetWindowTextA("Device Status: Offline.");
		
		}
	else {					// else try and open it
		CUsb.OpenDevice();
		if(CUsb.IsOpen()) {
			GetDlgItem(ID_BUTTON_OPEN)->SetWindowTextA("Close");
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA(""); // Clear warnings
			GetDlgItem(IDC_STATIC_DEVICE)->SetWindowTextA("Device Status: Online.");

			DelcomDeviceInfoStruct Info;
			if(CUsb.GetDeviceInfo(&Info)) {
				GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to read device infomation!");
				return;
				}
			

			// Read Device Type, Version & Serial Number
			sprintf(str,"Device Status: Online.\nDeviceType:%u  Serial#:%u  Version:%u  DateCode:%u/%u/%u",
					Info.Family, Info.Serial, Info.Version, Info.Month, Info.Day, 2000+Info.Year);
			GetDlgItem(IDC_STATIC_DEVICE)->SetWindowTextA(str);

			UpdateLED();

			// Enable timer
			SetTimer(ID_MAIN_TIMER, TIMER_PERIOD, 0 ); 
			}
		else {
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Unable to open device.");
			GetDlgItem(IDC_STATIC_DEVICE)->SetWindowTextA("Device Status: Offline.");
			
			}

	}
	
}

// -----------------------------------------------------//
// Called when the dialog is about to be destoryed
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnDestroy()
{
	CDialog::OnDestroy();
	CUsb.CloseDevice();

}


// -----------------------------------------------------//
// Toggle the LEP P10
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP10()
{

		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P10))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<0;
		else	TxPacket.Tx.DataMSB = 0x01<<0;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");


}

// -----------------------------------------------------//
// Toggle the LEP P11
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP11()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P11))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<1;
		else	TxPacket.Tx.DataMSB = 0x01<<1;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}

// -----------------------------------------------------//
// Toggle the LEP P12
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP12()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P12))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<2;
		else	TxPacket.Tx.DataMSB = 0x01<<2;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}

// -----------------------------------------------------//
// Toggle the LEP P13
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP13()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P13))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<3;
		else	TxPacket.Tx.DataMSB = 0x01<<3;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}

// -----------------------------------------------------//
// Toggle the LEP P14
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP14()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P14))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<4;
		else	TxPacket.Tx.DataMSB = 0x01<<4;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}

// -----------------------------------------------------//
// Toggle the LEP P15
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP15()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P15))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<5;
		else	TxPacket.Tx.DataMSB = 0x01<<5;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}

// -----------------------------------------------------//
// Toggle the LEP P16
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP16()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P16))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<6;
		else	TxPacket.Tx.DataMSB = 0x01<<6;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}

// -----------------------------------------------------//
// Toggle the LEP P17
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnBnClickedCheckLedP17()
{
		if(!CheckIfOpen()) return;	// check if device is open
		int i = ((CButton*)GetDlgItem(IDC_CHECK_LED_P17))->GetCheck(); // get the button state
		
		TxPacket.Tx.MajorCmd = 101;
		TxPacket.Tx.MinorCmd = 12;
		TxPacket.Tx.DataLSB = 0;
		TxPacket.Tx.DataMSB = 0;
		if(i)	TxPacket.Tx.DataLSB = 0x01<<7;
		else	TxPacket.Tx.DataMSB = 0x01<<7;
		
		if(CUsb.WriteCmd(&TxPacket, 8))
			GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to send set LED command!");

}


// -----------------------------------------------------//
// Checkif Open Open, if closed display warning
// -----------------------------------------------------//
int CHIDIOWINCDlg::CheckIfOpen(void)
{
	GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("");		// always clear the error window
	if(CUsb.IsOpen()) return(1);
	// else device closed
	GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Device not currently opened!");

	return 0;
}

// -----------------------------------------------------//
// Update the DIPSW VALUES
// -----------------------------------------------------//
int CHIDIOWINCDlg::UpdateDIPSW(void)
{
	if(!CUsb.IsOpen()) return(1);
	unsigned int Ports;
	if( CUsb.ReadPorts(&Ports))	{
		GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to read DIPSW!");
		KillTimer(ID_MAIN_TIMER); 
		return 1;
		}

	Ports = ~Ports; // invert to ports values
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P00))->SetCheck(0x1&(Ports>>0)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P01))->SetCheck(0x1&(Ports>>1)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P02))->SetCheck(0x1&(Ports>>2)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P03))->SetCheck(0x1&(Ports>>3)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P04))->SetCheck(0x1&(Ports>>4)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P05))->SetCheck(0x1&(Ports>>5)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P06))->SetCheck(0x1&(Ports>>6)); 
	((CButton*)GetDlgItem(IDC_CHECK_DIPSW_P07))->SetCheck(0x1&(Ports>>7)); 

	return 0;
}
// -----------------------------------------------------//
// Update the LED VALUES 
// Called on startup to init the LED values
// -----------------------------------------------------//
int CHIDIOWINCDlg::UpdateLED(void)
{
	if(!CUsb.IsOpen()) return(1);
	unsigned int Ports;
	if( CUsb.ReadPorts(&Ports))	{
		GetDlgItem(IDC_STATIC_ERROR)->SetWindowTextA("Warning: Failed to read LED!");
		KillTimer(ID_MAIN_TIMER); 
		return 1;
		}
	Ports =~Ports;	// invert the port values
	((CButton*)GetDlgItem(IDC_CHECK_LED_P10))->SetCheck(0x1&(Ports>>(8+0))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P11))->SetCheck(0x1&(Ports>>(8+1))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P12))->SetCheck(0x1&(Ports>>(8+2))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P13))->SetCheck(0x1&(Ports>>(8+3))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P14))->SetCheck(0x1&(Ports>>(8+4))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P15))->SetCheck(0x1&(Ports>>(8+5))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P16))->SetCheck(0x1&(Ports>>(8+6))); 
	((CButton*)GetDlgItem(IDC_CHECK_LED_P17))->SetCheck(0x1&(Ports>>(8+7))); 
	return 0;
}


// -----------------------------------------------------//
// Our timer event
// -----------------------------------------------------//
void CHIDIOWINCDlg::OnTimer(UINT_PTR nIDEvent)
{
	UpdateDIPSW();

	CDialog::OnTimer(nIDEvent);
}
