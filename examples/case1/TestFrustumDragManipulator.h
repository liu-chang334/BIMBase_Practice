#pragma once

class TestFrustumDragManipulator : public BPPointDragManipulator
{
	DefineSuper(BPPointDragManipulator)

public:
	static TestFrustumDragManipulator* Create();
protected:
	TestFrustumDragManipulator() = default;
	~TestFrustumDragManipulator() = default;

protected:
	//增加夹点控制点
	virtual bool _onCreateControls(::BIMBase::Core::BPEntityCR) override;
	//拖拽移动夹点
	virtual StatusInt _doDragControls(BPEntityR elHandle, BPBaseButtonEventCR ev, bool isDynamics) override;
	//选中构件时临时绘制
	virtual void _onDraw(BPEntityCR, BPViewportP) override ;
};


class TestFrustumDragManipulatorExtension : public ::BIMBase::Data::IBPDragManipulatorExtension
{
protected:
	virtual BPIDragManipulatorP _getIDragManipulator(::BIMBase::Core::BPEntityCR elHandle, ::BIMBase::Core::BPPickDataCP path) override;
};


