#include "stdafx.h"
#include "MySweepDragManipulatorDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

MySweepDragManipulatorDemo::MySweepDragManipulatorDemo()
{
}

MySweepDragManipulatorDemo::~MySweepDragManipulatorDemo()
{
}

MySweepDragManipulatorDemo* MySweepDragManipulatorDemo::Create()
{
	return new MySweepDragManipulatorDemo();
}

bool MySweepDragManipulatorDemo::_onCreateControls(::BIMBase::Core::BPEntityCR elHandle)
{
	BPDataPtr ptrData = BPDataUtil::getDataOnEntity(elHandle);
	if (!ptrData.isValid())
		return false;

	SweepDemo sweep;
	sweep.initFromData(*ptrData);

	// SweepDemo 的局部 X 方向表示路径方向。
	// 终点局部坐标为 (PathLength, 0, 0)。
	GePoint3d endPoint = GePoint3d::create(sweep.getPathLength(), 0, 0);

	// 转换到世界坐标，作为夹点位置。
	GeTransform trans = sweep.getPlacement().toTransform();
	trans.multiply(endPoint);

	addControlPoint(endPoint);

	return true;
}

StatusInt MySweepDragManipulatorDemo::_doDragControls(
	BPEntityR elHandle,
	BPBaseButtonEventCR ev,
	bool isDynamics)
{
	BPDataPtr ptrData = BPDataUtil::getDataOnEntity(elHandle);
	if (!ptrData.isValid())
		return ERROR;

	SweepDemo sweep;
	sweep.initFromData(*ptrData);

	GePoint3d cursorPt = GePoint3d::create(0, 0, 0);
	_getAdjustedPoint(cursorPt, ev);

	// 将鼠标点从世界坐标转换到 SweepDemo 的局部坐标。
	// 局部 X 值就是新的路径长度。
	GeTransform worldToLocal = sweep.getPlacement().toTransform();
	worldToLocal.setByInverse(worldToLocal);
	worldToLocal.multiply(cursorPt);

	double dNewPathLength = cursorPt.x;

	if (dNewPathLength < 100.0)
		dNewPathLength = 100.0;

	sweep.setPathLength(dNewPathLength);

	PModelId curModelId = ev.getViewport()->getTargetModel()->getModelId();

	IBPProjectManagerP pProjectManager = BPApplication::getInstance().getProjectManager();
	if (pProjectManager == nullptr)
		return ERROR;

	BPProjectP pProject = pProjectManager->getMainProject();
	if (pProject == nullptr)
		return ERROR;

	if (isDynamics)
	{
		BPGraphicsPtr ptrGraphics = sweep.createPhysicalGraphics(*pProject, curModelId, true);
		if (ptrGraphics.isValid())
		{
			BPGraphicsUtils::transformPhysicalGraphics(*ptrGraphics, sweep.getPlacement().toTransform());
			elHandle = ptrGraphics->getEntityR();
		}
	}
	else
	{
		return sweep.replaceInProject(*pProject);
	}

	return SUCCESS;
}

void MySweepDragManipulatorDemo::_onDraw(BPEntityCR elHandle, BPViewportP viewport)
{
	T_Super::_onDraw(elHandle, viewport);
}

BPIDragManipulatorP MySweepDragManipulatorDemoExtension::_getIDragManipulator(
	::BIMBase::Core::BPEntityCR elHandle,
	::BIMBase::Core::BPPickDataCP path)
{
	return MySweepDragManipulatorDemo::Create();
}
