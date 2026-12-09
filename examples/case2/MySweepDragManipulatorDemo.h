#pragma once

// SweepDemo 的夹点编辑器。
// 它负责告诉平台有哪些夹点、拖动夹点时怎么更新业务对象。
class MySweepDragManipulatorDemo : public BPPointDragManipulator
{
	DefineSuper(BPPointDragManipulator)

public:
	static MySweepDragManipulatorDemo* Create();

protected:
	MySweepDragManipulatorDemo();
	~MySweepDragManipulatorDemo();

	// 创建夹点：起点、终点、中点、半径点。
	virtual bool _onCreateControls(BPEntityCR eh) override;
	// 拖动夹点时实时修改 SweepDemo，并在结束时 replaceInProject。
	virtual StatusInt _doDragControls(BPEntityR elHandle, BPBaseButtonEventCR ev, bool isDynamics) override;
	virtual void _onDraw(BPEntityCR element, BPViewportP viewport) override;
};

// 把平台选中实体时的“获取夹点编辑器”动作转接到 MySweepDragManipulatorDemo。
class MySweepDragManipulatorDemoExtension : public IBPDragManipulatorExtension
{
protected:
	virtual BPIDragManipulatorP _getIDragManipulator(BPEntityCR elHandle, BPPickDataCP path) override;
};
