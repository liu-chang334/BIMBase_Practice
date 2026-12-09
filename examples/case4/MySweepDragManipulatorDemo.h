#pragma once
#include "SweepDemo.h"

/** @class
 *  @brief   扫掠体夹点编辑
 *  @note:  每个路径点生成一个夹点，拖拽后更新 起点/中点/终点字段并重建扫掠体。
 */
class MySweepDragManipulatorDemo : public BPPointDragManipulator
{
	DefineSuper(BPPointDragManipulator)

public:
	static MySweepDragManipulatorDemo* Create();

protected:
	MySweepDragManipulatorDemo();
	~MySweepDragManipulatorDemo();
	virtual bool _onCreateControls(::BIMBase::Core::BPEntityCR eh) override;
	virtual StatusInt _doDragControls(BPEntityR elHandle, BPBaseButtonEventCR ev, bool isDynamics) override;

private:
	SIZE_T __getActiveControlIndex(GePoint3dR originPt) const;
	void __resetDragState();
	void __applyEntitySymbology(DemoObject::SweepDemoCR sweep, BPProjectR project, PModelIdCR modelId, BPSymbology const* oldSymbology) const;

private:
	// 记录动态预览最后一次使用的点，最终确认直接复用，避免鼠标释放事件重新捕捉导致二次跳动。
	bool m_bHasDynamicDragPoint;
	SIZE_T m_dynamicDragIndex;
	GePoint3d m_dynamicDragPoint;
};

class MySweepDragManipulatorDemoExtension : public ::BIMBase::Data::IBPDragManipulatorExtension
{
protected:
	virtual BPIDragManipulatorP _getIDragManipulator(::BIMBase::Core::BPEntityCR elHandle, ::BIMBase::Core::BPPickDataCP path) override;
};
