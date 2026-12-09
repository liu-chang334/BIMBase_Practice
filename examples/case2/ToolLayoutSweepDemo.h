#pragma once

// 圆形截面扫掠体布置工具。
// 命令名为 layoutSweepDemo，用户在 BIMBase 命令行输入该命令后进入交互布置流程。
class ToolLayoutSweepDemo : public BIMBase::Core::BPPrimitiveTool
	, public Tracer::ITracerEvent
{
	DefineSuper(BPPrimitiveTool)

public:
	ToolLayoutSweepDemo();
	~ToolLayoutSweepDemo();

	enum SweepLayoutWay
	{
		// 方式一：直接指定扫掠路径的起点和终点。
		Path = 0,
		// 方式二：先指定路径，再激活垂直于路径的工作平面选择圆截面半径点。
		Section = 1,
	};

protected:
	virtual Utf8CP _getToolName() const override { return "layoutSweepDemo"; }
	virtual void _onPostInstall() override;
	virtual void _onRestartTool() override;
	virtual bool _onDataButton(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual bool _onResetButton(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual void _onDynamicFrame(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual bool _onModelMotion(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual bool _onKeyTransition(bool wentDown, ::p3d::platform::P3DVirtualKey key, bool shiftIsDown, bool ctrlIsDown) override;

	virtual void _onTracerTabEvent(const Tracer::TracerInfo& info) override;
	virtual void _onTracerEditedChanged(const Tracer::TracerInfo& info, int nSelId) override;
	virtual void _onTracerSureBtnClick(const Tracer::TracerInfo& info) override;
	virtual void _onTracerCancelBtnClick() override;
	virtual void _onTracerCoordBtnClick(const Tracer::TracerInfo& info) override;
	virtual void _onTracerEnterEdit() override;
	virtual void _onTracerExitEdit() override;

private:
	// 把当前 m_Sweep 加入工程，并清理本次交互点集。
	void __addSweep(PModelId modelId);
	// 根据用户输入的起点、终点和半径，组装 SweepDemo 的业务数据。
	void __createSweepData(GePoint3d const& ptStart, GePoint3d const& ptEnd, double sectionRadius);
	// 方式二使用：将临时工作平面切到横截面所在平面，方便用户点半径。
	void __prepareSectionWorkPlane();
	void __deactivateSectionWorkPlane();
	// 将用户点击点投影到本地 Y 方向，得到圆截面半径。
	double __measureSectionRadius(GePoint3d const& pt) const;
	// 从对话框读取当前选择的布置方式。
	void __readLayoutWay();
	void __updateDialogText();
	// 配置追踪器，让用户能通过键盘输入坐标/长度辅助布置。
	void __setTracer();
	void __sendMessage(const CString& msg);

private:
	// 当前布置方式，决定 _onDataButton 中点击点的解释方式。
	SweepLayoutWay m_eLayoutWay;
	// 保存本次命令已经点击的点；不同模式下点的含义不同。
	std::vector<GePoint3d> m_vctPts;
	// 布置过程中的临时业务对象，动态预览和最终入库都使用它。
	DemoObject::SweepDemo m_Sweep;
	double m_defaultLength;
	double m_sectionRadius;
	// 下面几个默认参数会写入新建的 SweepDemo，也会影响动态预览显示。
	int m_colorRed;
	int m_colorGreen;
	int m_colorBlue;
	int m_lineWeight;
	bool m_showPath;
	Tracer::TracerEvState m_tracerEv;
};
