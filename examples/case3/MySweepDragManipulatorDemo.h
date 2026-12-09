#pragma once

/** @class
 *  @brief SweepDemo path-length grip manipulator.
 *  @note  Drag the end grip point to change SweepDemo path length.
 */

class MySweepDragManipulatorDemo : public BPPointDragManipulator
{
	DefineSuper(BPPointDragManipulator)

public:
	static MySweepDragManipulatorDemo* Create();

protected:
	MySweepDragManipulatorDemo();
	~MySweepDragManipulatorDemo();

protected:
	// 选中 SweepDemo 时创建夹点
	virtual bool _onCreateControls(::BIMBase::Core::BPEntityCR elHandle) override;

	// 拖动夹点修改 SweepDemo
	virtual StatusInt _doDragControls(
		BPEntityR elHandle,
		BPBaseButtonEventCR ev,
		bool isDynamics) override;

	// 选中时临时绘制
	virtual void _onDraw(BPEntityCR elHandle, BPViewportP viewport) override;
};

class MySweepDragManipulatorDemoExtension : public ::BIMBase::Data::IBPDragManipulatorExtension
{
protected:
	virtual BPIDragManipulatorP _getIDragManipulator(
		::BIMBase::Core::BPEntityCR elHandle,
		::BIMBase::Core::BPPickDataCP path) override;
};