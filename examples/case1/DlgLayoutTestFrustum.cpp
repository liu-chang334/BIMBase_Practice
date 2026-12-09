#include "stdafx.h"
#include "afxdialogex.h"
#include "DlgLayoutTestFrustum.h"


IMPLEMENT_DYNAMIC(DlgLayoutTestFrustum, CDialogEx)



DlgLayoutTestFrustum::DlgLayoutTestFrustum(CWnd* pParent )
	: CDialogEx(DlgLayoutTestFrustum::IDD, pParent), m_nInputWay(0)
{}


BOOL DlgLayoutTestFrustum::OnInitDialog()
{
	((CButton*)GetDlgItem(IDC_RADIO_ONE_PT))->SetCheck(TRUE);
	return TRUE;
}


void DlgLayoutTestFrustum::OnBnClickedOnePt()
{
	m_nInputWay = 0;
}

void DlgLayoutTestFrustum::OnBnClickedTwoPts()
{
	m_nInputWay = 1;
}

void DlgLayoutTestFrustum::OnBnClickedRadioMultiPt()
{
	m_nInputWay = 2;
}

void DlgLayoutTestFrustum::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

void DlgLayoutTestFrustum::updateUI()
{
	if (m_nInputWay == 0)
	{
		((CButton*)GetDlgItem(IDC_RADIO_ONE_PT))->SetCheck(TRUE);
		((CButton*)GetDlgItem(IDC_RADIO_TWO_PT))->SetCheck(false);
		((CButton*)GetDlgItem(IDC_RADIO_MULTI_PT))->SetCheck(false);
	}
	else if (m_nInputWay == 1)
	{
		((CButton*)GetDlgItem(IDC_RADIO_TWO_PT))->SetCheck(TRUE);
		((CButton*)GetDlgItem(IDC_RADIO_ONE_PT))->SetCheck(false);
		((CButton*)GetDlgItem(IDC_RADIO_MULTI_PT))->SetCheck(false);
	}
	else
	{
		((CButton*)GetDlgItem(IDC_RADIO_MULTI_PT))->SetCheck(TRUE);
		((CButton*)GetDlgItem(IDC_RADIO_ONE_PT))->SetCheck(false);
		((CButton*)GetDlgItem(IDC_RADIO_TWO_PT))->SetCheck(false);
	}
}

BEGIN_MESSAGE_MAP(DlgLayoutTestFrustum, CDialogEx)
	ON_BN_CLICKED(IDC_RADIO_ONE_PT, &DlgLayoutTestFrustum::OnBnClickedOnePt)
	ON_BN_CLICKED(IDC_RADIO_TWO_PT, &DlgLayoutTestFrustum::OnBnClickedTwoPts)
	ON_BN_CLICKED(IDC_RADIO_MULTI_PT, &DlgLayoutTestFrustum::OnBnClickedRadioMultiPt)
END_MESSAGE_MAP()