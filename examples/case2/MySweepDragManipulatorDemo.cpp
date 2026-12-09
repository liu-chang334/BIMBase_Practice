#include "stdafx.h"
#include "MySweepDragManipulatorDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

// 在当前夹点集合中找出被高亮/选中的那个点。
// 返回 selectedIndex 后，_doDragControls 才知道用户拖的是起点、终点、中点还是半径点。
static bool GetSelectedControl(BPPointDragManipulator::ControlPointVector const& controls, SIZE_T& selectedIndex, GePoint3d& selectedPoint)
{
	selectedIndex = (SIZE_T)-1;
	for (SIZE_T i = 0; i < controls.m_locations.size(); ++i)
	{
		if (BPPointDragManipulator::CONTROL_STATE_Flashed == controls.m_locations[i]->m_state)
		{
			selectedIndex = i;
			selectedPoint = controls.m_locations[i]->m_point;
			return true;
		}
	}

	return false;
}

MySweepDragManipulatorDemo::MySweepDragManipulatorDemo()
{
}

MySweepDragManipulatorDemo::~MySweepDragManipulatorDemo()
{
}

bool MySweepDragManipulatorDemo::_onCreateControls(BPEntityCR eh)
{
	// 从实体上取 BPData，再还原成 SweepDemo 临时对象。
	// 这里不需要拿完整 IBPObject，因为只读取夹点位置，initFromData 已经足够。
	BPDataPtr ptrData = BPDataUtil::getDataOnEntity(eh);
	if (!ptrData.isValid())
		return false;

	SweepDemo sweep;
	sweep.initFromData(*ptrData);

	// 四个夹点的顺序很重要，_doDragControls 会按 index 分别处理。
	addControlPoint(sweep.getStartPoint());
	addControlPoint(sweep.getEndPoint());
	addControlPoint(sweep.getMiddlePoint());
	addControlPoint(sweep.getRadiusGripPoint());

	return true;
}

StatusInt MySweepDragManipulatorDemo::_doDragControls(BPEntityR elHandle, BPBaseButtonEventCR ev, bool isDynamics)
{
	// 每次拖动都从当前实体数据还原业务对象，然后根据鼠标位置更新它。
	BPDataPtr ptrData = BPDataUtil::getDataOnEntity(elHandle);
	if (!ptrData.isValid())
		return ERROR;

	SweepDemo sweep;
	sweep.initFromData(*ptrData);

	GePoint3d cursorPt = GePoint3d::create(0, 0, 0);
	// _getAdjustedPoint 会考虑捕捉、正交等平台输入修正，得到真正用于编辑的点。
	_getAdjustedPoint(cursorPt, ev);

	GePoint3d selectedPoint;
	SIZE_T selectedIndex = (SIZE_T)-1;
	if (!GetSelectedControl(m_controls, selectedIndex, selectedPoint))
		return ERROR;

	if (selectedIndex == 0)
	{
		// 起点夹点：终点固定；已有圆弧时保留原中点的弯曲趋势。
		GePoint3d ptMiddle = sweep.getMiddlePoint();
		if (sweep.isArcPath())
			sweep.setPathByThreePoints(cursorPt, ptMiddle, sweep.getEndPoint());
		else
			sweep.setPathByPoints(cursorPt, sweep.getEndPoint());
	}
	else if (selectedIndex == 1)
	{
		// 终点夹点：起点固定；已有圆弧时保留原中点的弯曲趋势。
		GePoint3d ptMiddle = sweep.getMiddlePoint();
		if (sweep.isArcPath())
			sweep.setPathByThreePoints(sweep.getStartPoint(), ptMiddle, cursorPt);
		else
			sweep.setPathByPoints(sweep.getStartPoint(), cursorPt);
	}
	else if (selectedIndex == 2)
	{
		// 中点夹点：起点和终点不动，只修改三点圆弧上的中点。
		// setMiddlePoint 会去掉鼠标位移中的局部 X 分量，因此夹点只能在局部 Y/Z 平面内移动。
		sweep.setMiddlePoint(cursorPt);
	}
	else if (selectedIndex == 3)
	{
		// 半径夹点：计算鼠标点到起点切线的垂直距离。
		// 因此无论路径是直线还是圆弧，半径始终在起点的法截面内测量。
		GeVec3d tangent = sweep.getStartTangent();
		GeVec3d vecMeasure = cursorPt - sweep.getStartPoint();
		double radius = (vecMeasure ^ tangent).magnitude();
		sweep.setSectionRadius(max(1.0, radius));
	}

	if (ev.getViewport() == nullptr || ev.getViewport()->getTargetModel() == nullptr)
		return ERROR;

	PModelId curModelId = ev.getViewport()->getTargetModel()->getModelId();
	BPProjectP pProject = ev.getViewport()->getTargetModel()->getBPProject();
	if (pProject == nullptr)
		return ERROR;

	if (isDynamics)
	{
		// 动态拖动阶段只生成临时图形给平台预览，不写入工程。
		BPGraphicsPtr ptrGraphics = sweep.createPhysicalGraphics(*pProject, curModelId, true);
		if (ptrGraphics.isValid())
		{
			BPGraphicsUtils::transformPhysicalGraphics(*ptrGraphics, sweep.getPlacement().toTransform());
			elHandle = ptrGraphics->getEntityR();
		}
	}
	else
	{
		// 鼠标释放后才真正替换工程对象，触发数据保存和图形刷新。
		return sweep.replaceInProject(*pProject);
	}

	return SUCCESS;
}

void MySweepDragManipulatorDemo::_onDraw(BPEntityCR element, BPViewportP viewport)
{
	T_Super::_onDraw(element, viewport);
}

MySweepDragManipulatorDemo* MySweepDragManipulatorDemo::Create()
{
	return new MySweepDragManipulatorDemo();
}

BPIDragManipulatorP MySweepDragManipulatorDemoExtension::_getIDragManipulator(BPEntityCR elHandle, BPPickDataCP path)
{
	// 平台通过扩展类拿到具体夹点编辑器实例。
	return MySweepDragManipulatorDemo::Create();
}
