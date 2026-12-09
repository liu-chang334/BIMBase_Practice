#include "stdafx.h"
#include "DlgLayoutSweepDemo.h"
#include "afxdialogex.h"

IMPLEMENT_DYNAMIC(DlgLayoutSweepDemo, CDialogEx)

DlgLayoutSweepDemo::DlgLayoutSweepDemo(CWnd* pParent /*=NULL*/)
	: CDialogEx(DlgLayoutSweepDemo::IDD, pParent)
{
	m_nInputWay = 0;
}

DlgLayoutSweepDemo::~DlgLayoutSweepDemo()
{
}

void DlgLayoutSweepDemo::updateUI()
{
	((CButton*)GetDlgItem(IDC_RADIO_ONE_PT))->SetWindowTextW(L"路径布置");
	((CButton*)GetDlgItem(IDC_RADIO_TWO_PT))->SetWindowTextW(L"截面布置");
	// 扫掠体只有两种布置方式，第三个单选按钮来自复用的墙布置资源，这里隐藏避免面板状态混乱。
	GetDlgItem(IDC_RADIO_MULTI_PT)->ShowWindow(SW_HIDE);
	((CButton*)GetDlgItem(IDC_RADIO_ONE_PT))->SetCheck(m_nInputWay == 0);
	((CButton*)GetDlgItem(IDC_RADIO_TWO_PT))->SetCheck(m_nInputWay == 1);
	((CButton*)GetDlgItem(IDC_RADIO_MULTI_PT))->SetCheck(FALSE);
}

void DlgLayoutSweepDemo::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(DlgLayoutSweepDemo, CDialogEx)
	ON_BN_CLICKED(IDC_RADIO_ONE_PT, &DlgLayoutSweepDemo::OnBnClickedPathMode)
	ON_BN_CLICKED(IDC_RADIO_TWO_PT, &DlgLayoutSweepDemo::OnBnClickedSectionMode)
	ON_BN_CLICKED(IDC_RADIO_MULTI_PT, &DlgLayoutSweepDemo::OnBnClickedMultiMode)
END_MESSAGE_MAP()

void DlgLayoutSweepDemo::OnBnClickedPathMode()
{
	m_nInputWay = 0;
	// 从截面布置切回路径布置时关闭临时工作平面，避免路径点继续落在截面 UCS 上。
	BPTempUcsMngr::deactivate();
	updateUI();
}

void DlgLayoutSweepDemo::OnBnClickedSectionMode()
{
	m_nInputWay = 1;
	// 用户点击“截面布置”后应立即进入工作平面选点状态，而不是等下一次视图事件再激活。
	BPTempUcsMngr::activate();
	updateUI();
}

void DlgLayoutSweepDemo::OnBnClickedMultiMode()
{
	m_nInputWay = 0;
	BPTempUcsMngr::deactivate();
	updateUI();
}

BOOL DlgLayoutSweepDemo::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	updateUI();
	return TRUE;
}
