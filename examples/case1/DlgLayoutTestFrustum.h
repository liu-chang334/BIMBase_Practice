#pragma once
#include "resource.h"


class DlgLayoutTestFrustum : public CDialogEx
{
	DECLARE_DYNAMIC(DlgLayoutTestFrustum)

public:
	DlgLayoutTestFrustum(CWnd* pParent = NULL);   // 标准构造函数
	virtual ~DlgLayoutTestFrustum() {};

	// 对话框数据
	enum { IDD = IDD_DLG_LAYOUT_WALL };

public:
	void updateUI();

public:
	int m_nInputWay;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持
	virtual BOOL OnInitDialog();

	DECLARE_MESSAGE_MAP()

	afx_msg void OnBnClickedOnePt();
	afx_msg void OnBnClickedTwoPts();
	afx_msg void OnBnClickedRadioMultiPt();
};


