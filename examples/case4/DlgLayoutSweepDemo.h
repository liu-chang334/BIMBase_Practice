#pragma once
#include "resource.h"

/** @class
 *  @brief   扫掠体布置方式对话框
 *  @note:  复用示例里的三单选按钮资源：只显示指定路径和指定横截面两种布置方式。
 */
class DlgLayoutSweepDemo : public CDialogEx
{
	DECLARE_DYNAMIC(DlgLayoutSweepDemo)

public:
	DlgLayoutSweepDemo(CWnd* pParent = NULL);
	virtual ~DlgLayoutSweepDemo();

	enum { IDD = IDD_DLG_LAYOUT_WALL };

public:
	void updateUI();
	int m_nInputWay;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	DECLARE_MESSAGE_MAP()

	afx_msg void OnBnClickedPathMode();
	afx_msg void OnBnClickedSectionMode();
	afx_msg void OnBnClickedMultiMode();
};
