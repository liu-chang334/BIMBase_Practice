#pragma once
#include "SweepDemo.h"

class ToolLayoutSweepDemo : public BIMBase::Core::BPPrimitiveTool
						  , public Tracer::ITracerEvent
{
	DefineSuper(BPPrimitiveTool)
public:
	ToolLayoutSweepDemo();
	~ToolLayoutSweepDemo();

	enum SweepLayoutWay
	{
		PathMode = 0,
		SectionMode = 1,
	};

protected:
	virtual Utf8CP _getToolName() const override { return "layoutSweepDemo"; }
	virtual void _onPostInstall() override;
	virtual void _onRestartTool() override;
	virtual bool _onDataButton(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual bool _onResetButton(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual void _onDynamicFrame(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual bool _onModelMotion(BIMBase::Core::BPBaseButtonEventCP ev) override;
	virtual void _onUserInput(const wchar_t* str, BPBaseButtonEventCP ev) override;
	virtual bool _onKeyTransition(bool wentDown, ::p3d::platform::P3DVirtualKey key, bool shiftIsDown, bool ctrlIsDown) override;
	virtual void _exitTool() override;

	virtual void _onTracerTabEvent(const Tracer::TracerInfo& info) override;
	virtual void _onTracerEditedChanged(const Tracer::TracerInfo& info, int nSelId) override;
	virtual void _onTracerSureBtnClick(const Tracer::TracerInfo& info) override;
	virtual void _onTracerCancelBtnClick() override;
	virtual void _onTracerCoordBtnClick(const Tracer::TracerInfo& info) override;
	virtual void _onTracerEnterEdit() override;
	virtual void _onTracerExitEdit() override;

private:
	void __syncDialogOptions();
	void __setLayoutWay(SweepLayoutWay layoutWay);
	void __resetInputState();
	void __setTracer();
	void __appendCurrentPoint(GePoint3dCR pt);
	GePoint3d __toWorkPlaneSectionPoint(GePoint3dCR pt) const;
	GePoint3d __toWorldPlaneSectionPoint(GePoint3dCR localPt) const;
	GePoint3d __getSectionCenterPoint(std::vector<GePoint3d> const& sectionPoints) const;
	double __getSectionRadius(std::vector<GePoint3d> const& sectionPoints) const;
	std::vector<GePoint3d> __createDefaultSectionPath(std::vector<GePoint3d> const& sectionPoints) const;
	GeVec3d __getWorkPlaneNormal() const;
	void __initSweepData(DemoObject::SweepDemoR sweep, std::vector<GePoint3d> const& pathPoints, std::vector<GePoint3d> const& sectionPoints) const;
	void __addSweep(DemoObject::SweepDemoR sweep, PModelId modelId);
	void __drawDynamics(BPBaseButtonEventCP ev, GePoint3dCR ptDynamic);
	void __applyEntitySymbology(DemoObject::SweepDemoCR sweep, BPProjectR project, PModelId modelId);
	void __sendMessage(const CString& msg);

private:
	SweepLayoutWay m_eLayoutWay;
	std::vector<GePoint3d> m_pathPoints;
	std::vector<GePoint3d> m_sectionPoints;
	bool m_bSectionWorkPlaneActive;
	Tracer::TracerEvState m_tracerEv;
};
