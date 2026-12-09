#pragma once
#include "SweepDemo.h"

/** @class
*  @brief   SweepDemo 扫掠体布置工具
*  @author  wengjiangtao
*  @date    2026/6/1
*/

class ToolLayoutSweepDemo : public BPPrimitiveTool
{
	DefineSuper(BPPrimitiveTool)

public:

	enum SweepLayoutWay
	{
		PathWay = 0,      // 指定扫掠体路径
		SectionWay = 1   // 指定扫掠体横截面
	};

	ToolLayoutSweepDemo();
	~ToolLayoutSweepDemo();

protected:
	// 工具名称，命令注册后可通过命令启动
	virtual ::p3d::Utf8CP _getToolName() const override { return "layoutSweepDemo"; }

	// 工具安装后调用
	virtual void _onPostInstall() override;

	// 重启工具
	virtual void _onRestartTool() override;

	// 鼠标左键点击
	virtual bool _onDataButton(BPBaseButtonEventCP ev) override;

	// 鼠标右键退出
	virtual bool _onResetButton(BPBaseButtonEventCP ev) override;

	// 鼠标移动，用于开启动态
	virtual bool _onModelMotion(BPBaseButtonEventCP ev) override;

	// 动态预览
	virtual void _onDynamicFrame(BPBaseButtonEventCP ev) override;

	// 键盘事件声明
	virtual bool _onKeyTransition(
		bool wentDown,
		::p3d::platform::P3DVirtualKey key,
		bool shiftIsDown,
		bool ctrlIsDown) override;

private:
	// 根据点创建对象数据
	void __createOnePtData(GePoint3d ptOri);

	void __createTwoPtData(GePoint3d ptStart, GePoint3d ptEnd);

	// 添加对象到工程
	void __addSweep(PModelId modelId);


	// 创建截面
	void __createSectionData(GePoint3d ptFirst, GePoint3d ptSecond);

private:
	DemoObject::SweepDemo m_Sweep;

	double m_dPathLength;
	double m_dSectionWidth;
	double m_dSectionHeight;
	int m_nSectionType;
	bool m_bIsClosed;

	int m_nPathType; // 0-直线扫掠，1-圆弧扫掠

	pvector<GePoint3d> m_vctPts;

	SweepLayoutWay m_eLayoutWay;
};