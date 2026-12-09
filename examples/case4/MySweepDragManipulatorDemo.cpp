#include "stdafx.h"
#include "MySweepDragManipulatorDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

MySweepDragManipulatorDemo::MySweepDragManipulatorDemo()
{
	m_bHasDynamicDragPoint = false;
	m_dynamicDragIndex = (SIZE_T)-1;
	m_dynamicDragPoint = GePoint3d::createByZero();
}

MySweepDragManipulatorDemo::~MySweepDragManipulatorDemo()
{
}

bool MySweepDragManipulatorDemo::_onCreateControls(::BIMBase::Core::BPEntityCR eh)
{
	BPDataPtr ptrData = BPDataUtil::getDataOnEntity(eh);
	if (!ptrData.isValid())
		return false;
	SweepDemo sweep;
	if (SUCCESS != sweep.initFromData(*ptrData))
		return false;
	// 每个路径控制点对应一个夹点，拖动后直接更新起点/中点/终点字段。
	m_bHasDynamicDragPoint = false;
	m_dynamicDragIndex = (SIZE_T)-1;
	std::vector<GePoint3d> pathPoints = sweep.getPathPointArray();
	for (size_t i = 0; i < pathPoints.size(); ++i)
		addControlPoint(pathPoints[i]);
	return !pathPoints.empty();
}

StatusInt MySweepDragManipulatorDemo::_doDragControls(BPEntityR elHandle, BPBaseButtonEventCR ev, bool isDynamics)
{
	BPDataPtr ptrData = BPDataUtil::getDataOnEntity(elHandle);
	if (!ptrData.isValid())
		return ERROR;
	SweepDemo sweep;
	if (SUCCESS != sweep.initFromData(*ptrData))
		return ERROR;

	GePoint3d controlOriginPt;
	SIZE_T index = __getActiveControlIndex(controlOriginPt);
	if ((SIZE_T)-1 == index)
		return ERROR;
	std::vector<GePoint3d> pathPoints = sweep.getPathPointArray();
	if (index >= pathPoints.size())
		return ERROR;

	if (ev.getPoint() == nullptr)
		return ERROR;
	GePoint3d cursorPt = GePoint3d::createByZero();
	_getAdjustedPoint(cursorPt, ev);
	// 动态预览和最终落库必须使用同一个点；否则释放鼠标时重新捕捉会偶发把对象再挪一下。
	if (!isDynamics && m_bHasDynamicDragPoint && m_dynamicDragIndex == index)
		cursorPt = m_dynamicDragPoint;

	pathPoints[index] = cursorPt;
	sweep.setPathPointArray(pathPoints);

	BPModelP pModel = ev.getViewport()->getTargetModel();
	if (pModel == nullptr)
		return ERROR;
	PModelId curModelId = pModel->getModelId();
	BPProjectP pProject = BPApplication::getInstance().getProjectManager()->getMainProject();
	if (pProject == nullptr)
		return ERROR;

	if (isDynamics)
	{
		// 缓存当前动态帧的确认点，最终点击时复用，保证“看到哪里就落在哪里”。
		m_bHasDynamicDragPoint = true;
		m_dynamicDragIndex = index;
		m_dynamicDragPoint = cursorPt;
		BPGraphicsPtr ptrGraphics = sweep.createPhysicalGraphics(*pProject, curModelId, true);
		if (ptrGraphics.isValid())
			elHandle = ptrGraphics->getEntityR();
		return SUCCESS;
	}

	BPSymbology oldSymbology;
	bool hasOldSymbology = false;
	BPGraphicsPtr ptrOldGraphics = BPGraphics::getGraphicsFromEntity(elHandle);
	if (ptrOldGraphics.isValid())
	{
		oldSymbology = ptrOldGraphics->getSymbology();
		hasOldSymbology = true;
	}

	// 鼠标释放后将更新后的路径点写回 schema 并重建实体。
	StatusInt status = sweep.replaceInProject(*pProject);
	if (SUCCESS != status)
		return status;
	for (size_t i = 0; i < pathPoints.size() && i < m_controls.m_locations.size(); ++i)
		m_controls.m_locations[i]->m_point = pathPoints[i];
	// 确认后立刻退出本次夹点编辑状态，避免同一次点击后再次命中活动夹点。
	__resetDragState();
	__applyEntitySymbology(sweep, *pProject, curModelId, hasOldSymbology ? &oldSymbology : nullptr);
	return SUCCESS;
}

SIZE_T MySweepDragManipulatorDemo::__getActiveControlIndex(GePoint3dR originPt) const
{
	for (SIZE_T i = 0; i < m_controls.m_locations.size(); ++i)
	{
		if (CONTROL_STATE_Flashed == m_controls.m_locations[i]->m_state)
		{
			originPt = m_controls.m_locations[i]->m_point;
			return i;
		}
	}
	return (SIZE_T)-1;
}

void MySweepDragManipulatorDemo::__resetDragState()
{
	m_bHasDynamicDragPoint = false;
	m_dynamicDragIndex = (SIZE_T)-1;
	m_dynamicDragPoint = GePoint3d::createByZero();
	// BPPointDragManipulator 通过 m_nSelected 判断是否仍处于夹点选中/拖拽状态，确认后必须同步清零。
	m_nSelected = 0;
	m_anchorIndex = (SIZE_T)-1;
	m_anchorPt = GePoint3d::createByZero();
	for (SIZE_T i = 0; i < m_controls.m_locations.size(); ++i)
	{
		if (m_controls.m_locations[i] != nullptr)
			m_controls.m_locations[i]->m_state = CONTROL_STATE_UnSelected;
	}
}

void MySweepDragManipulatorDemo::__applyEntitySymbology(SweepDemoCR sweep, BPProjectR project, PModelIdCR modelId, BPSymbology const* oldSymbology) const
{
	BPDataKey key = sweep.getDataKey();
	BPEntityId entityId = BPEntityUtil::getPrimaryEntityWithData(project, key, modelId);
	BPEntity entity(entityId, project);
	BPGraphicsPtr ptrGraphics = BPGraphics::getGraphicsFromEntity(entity);
	if (ptrGraphics.isNull())
		return;
	BPSymbology symbology = oldSymbology != nullptr ? *oldSymbology : ptrGraphics->getSymbology();
	if (oldSymbology == nullptr)
	{
		// 没有原图元样式时才使用业务字段颜色；夹点编辑时优先保持对象当前显示颜色。
		BPColorDef colorDef(sweep.getColorRed(), sweep.getColorGreen(), sweep.getColorBlue());
		symbology.color = BPColorUtil::getEntityColor(colorDef, project, true);
	}
	int lineWeight = (int)sweep.getLineWeight();
	if (lineWeight < 0) lineWeight = 0;
	if (lineWeight > 64) lineWeight = 64;
	symbology.weight = (UInt32)lineWeight;
	ptrGraphics->setSymbologySource(BPSymbologySource::enEntity);
	ptrGraphics->setSymbology(symbology);
	ptrGraphics->updateEntityWithGraphics(&entity);
}

MySweepDragManipulatorDemo* MySweepDragManipulatorDemo::Create()
{
	return new MySweepDragManipulatorDemo();
}

BPIDragManipulatorP MySweepDragManipulatorDemoExtension::_getIDragManipulator(::BIMBase::Core::BPEntityCR elHandle, ::BIMBase::Core::BPPickDataCP path)
{
	return MySweepDragManipulatorDemo::Create();
}
