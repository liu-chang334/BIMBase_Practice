#include "stdafx.h"
#include "ToolLayoutSweepDemo.h"

ToolLayoutSweepDemo::ToolLayoutSweepDemo()
{
	// 默认参数
	m_dPathLength = 5000.0;
	m_dSectionWidth = 800.0;
	m_dSectionHeight = 600.0;
	m_nSectionType = 0;
	m_bIsClosed = false;

	// 路径类型：0-直线扫掠，1-圆弧扫掠
	m_nPathType = 0;

	// 默认进入路径布置模式
	m_eLayoutWay = PathWay;
}

ToolLayoutSweepDemo::~ToolLayoutSweepDemo()
{
}

void ToolLayoutSweepDemo::_onPostInstall()
{
	T_Super::_onPostInstall();

	// 开启捕捉，支持追踪器指定点
	BPSnap::getInstance().enableLocate(false);
	BPSnap::getInstance().enableSnap(true);

	BPUserInputManager::outPutPromptToCommandBar(
		Utf8String(L"当前为直线扫掠路径模式：请选择路径起点；Left直线，Right圆弧，Up/Down截面"));
}

void ToolLayoutSweepDemo::_onRestartTool()
{
	ToolLayoutSweepDemo* newTool = new ToolLayoutSweepDemo();
	newTool->installTool();
}

bool ToolLayoutSweepDemo::_onDataButton(BPBaseButtonEventCP ev)
{
	if (ev == nullptr || ev->getPoint() == nullptr || ev->getViewport() == nullptr)
		return false;

	GePoint3d ptCur = *ev->getPoint();
	PModelId curModelId = ev->getViewport()->getTargetModel()->getModelId();

	// 固定到当前楼层平面，避免鼠标点带入异常 Z 值
	ptCur.z = 0;

	// 保存当前点击点
	m_vctPts.push_back(ptCur);

	if (m_eLayoutWay == PathWay)
	{
		// 路径模式：第一个点只是起点
		if (m_vctPts.size() == 1)
		{
			BPUserInputManager::outPutPromptToCommandBar(
				Utf8String(L"请选择扫掠体路径下一点，右键结束"));
			return false;
		}

		// 从第二个点开始，每次用“上一个点 -> 当前点”生成一段
		int nSize = (int)m_vctPts.size();
		GePoint3d ptStart = m_vctPts[nSize - 2];
		GePoint3d ptEnd = m_vctPts[nSize - 1];

		// 防止两点过近导致方向向量计算异常
		if (ptStart.distance(ptEnd) < 1.0)
		{
			BPUserInputManager::outPutPromptToCommandBar(
				Utf8String(L"两点距离过近，请重新选择下一点"));
			return false;
		}

		__createTwoPtData(ptStart, ptEnd);
		__addSweep(curModelId);

		if (m_nPathType == 0)
		{
			BPUserInputManager::outPutPromptToCommandBar(
				Utf8String(L"已生成一段直线扫掠体，请继续选择下一点，右键结束"));
		}
		else
		{
			BPUserInputManager::outPutPromptToCommandBar(
				Utf8String(L"已生成一段圆弧扫掠体，请继续选择下一点，右键结束"));
		}
	}
	else
	{
		// 截面模式：两点确定截面，只生成一个扫掠体
		if (m_vctPts.size() == 1)
		{
			BPUserInputManager::outPutPromptToCommandBar(
				Utf8String(L"请选择扫掠体截面第二点"));
			return false;
		}

		if (m_vctPts.size() == 2)
		{
			__createSectionData(m_vctPts[0], m_vctPts[1]);
			__addSweep(curModelId);

			// 截面布置是两点一次，完成后清空
			m_vctPts.clear();

			BPUserInputManager::outPutPromptToCommandBar(
				Utf8String(L"扫掠体截面布置完成"));
		}
	}

	BPViewportP pViewPort = BPViewManager::getInstance().getActivedViewport();
	if (pViewPort)
		pViewPort->updateView();

	return true;
}

bool ToolLayoutSweepDemo::_onResetButton(BPBaseButtonEventCP ev)
{
	// 右键结束当前布置
	m_vctPts.clear();

	BPUserInputManager::outPutPromptToCommandBar(
		Utf8String(L"扫掠体布置结束"));

	_exitTool();
	return true;
}

bool ToolLayoutSweepDemo::_onModelMotion(BPBaseButtonEventCP ev)
{
	// 开启动态显示
	if (!getDynamicsStarted())
		_beginDynamics();

	return true;
}

void ToolLayoutSweepDemo::_onDynamicFrame(BPBaseButtonEventCP ev)
{
	if (ev == nullptr || ev->getPoint() == nullptr || ev->getViewport() == nullptr)
		return;

	GePoint3d ptDynamic = *ev->getPoint();
	ptDynamic.z = 0;

	BPProjectP pProject = ev->getViewport()->getTargetModel()->getBPProject();
	if (pProject == nullptr)
		return;

	PModelId curModelId = ev->getViewport()->getTargetModel()->getModelId();

	if (m_eLayoutWay == PathWay)
	{
		// 路径模式：动态预览“最后一个已点击点 -> 当前鼠标点”
		if (m_vctPts.size() < 1)
			return;

		int nSize = (int)m_vctPts.size();
		GePoint3d ptStart = m_vctPts[nSize - 1];

		if (ptStart.distance(ptDynamic) < 1.0)
			return;

		__createTwoPtData(ptStart, ptDynamic);
	}
	else
	{
		// 截面模式：动态预览截面第二点
		if (m_vctPts.size() != 1)
			return;

		__createSectionData(m_vctPts[0], ptDynamic);
	}

	BPGraphicsPtr ptrGraphics = m_Sweep.createPhysicalGraphics(*pProject, curModelId, true);
	if (!ptrGraphics.isValid())
		return;

	BPGraphicsUtils::transformPhysicalGraphics(*ptrGraphics, m_Sweep.getPlacement().toTransform());
	ptrGraphics->finish();

	BPRedrawEntitys redrawElems;
	redrawElems.setDrawMode(BPDrawMode::enTempDraw);
	redrawElems.setDrawPurpose(BPDrawPurpose::enDynamics);
	redrawElems.setDynamicsViews(ev->getViewport());
	redrawElems.doRedraw(ptrGraphics->getEntityR());
}

bool ToolLayoutSweepDemo::_onKeyTransition(
	bool wentDown,
	::p3d::platform::P3DVirtualKey key,
	bool shiftIsDown,
	bool ctrlIsDown)
{
	if (!wentDown)
		return true;

	switch (key)
	{
	case ::p3d::platform::P3DVirtualKey::Left:
	{
		// 左键：直线路径布置模式
		m_vctPts.clear();
		m_eLayoutWay = PathWay;
		m_nPathType = 0;

		BPUserInputManager::outPutPromptToCommandBar(
			Utf8String(L"当前为直线扫掠路径模式：请选择路径起点"));
		break;
	}

	case ::p3d::platform::P3DVirtualKey::Right:
	{
		// 右键：圆弧路径布置模式
		m_vctPts.clear();
		m_eLayoutWay = PathWay;
		m_nPathType = 1;

		BPUserInputManager::outPutPromptToCommandBar(
			Utf8String(L"当前为圆弧扫掠路径模式：请选择路径起点"));
		break;
	}

	case ::p3d::platform::P3DVirtualKey::Up:
	case ::p3d::platform::P3DVirtualKey::Down:
	{
		// 上/下键：截面布置模式
		m_vctPts.clear();
		m_eLayoutWay = SectionWay;

		BPUserInputManager::outPutPromptToCommandBar(
			Utf8String(L"当前为截面布置模式：请选择截面第一点"));
		break;
	}

	default:
		break;
	}

	return true;
}

void ToolLayoutSweepDemo::__createOnePtData(GePoint3d ptOri)
{
	BPPlacement placementNew = m_Sweep.getPlacement();
	placementNew.setOrigin(ptOri);

	m_Sweep.setPlacement(placementNew);
	m_Sweep.setPathLength(m_dPathLength);

	// 设置路径类型：0-直线扫掠，1-圆弧扫掠
	m_Sweep.setPathType(m_nPathType);

	m_Sweep.setSectionWidth(m_dSectionWidth);
	m_Sweep.setSectionHeight(m_dSectionHeight);
	m_Sweep.setSectionType(m_nSectionType);
	m_Sweep.setIsClosed(m_bIsClosed);
	m_Sweep.setMaterialName("Default");
}

void ToolLayoutSweepDemo::__createTwoPtData(GePoint3d ptStart, GePoint3d ptEnd)
{
	double dLength = ptStart.distance(ptEnd);
	if (dLength < 1.0)
		dLength = 1.0;

	// 根据两点方向确定局部 X 轴
	GeVec3d vecX = GeVec3d::createByStartEndNormalize(ptStart, ptEnd);
	GeVec3d vecZ = GeVec3d::create(0, 0, 1);

	// 根据 Z 轴和 X 轴叉乘得到局部 Y 轴
	GeVec3d vecY = vecZ ^ vecX;

	// 根据原点和三个方向轴创建放置矩阵
	GeTransform tran = GeTransform::createByOriginAndVectors(ptStart, vecX, vecY, vecZ);

	BPPlacement placement;
	placement.fromTransform(tran);

	m_Sweep.setPlacement(placement);
	m_Sweep.setPathLength(dLength);

	// 设置路径类型：0-直线扫掠，1-圆弧扫掠
	m_Sweep.setPathType(m_nPathType);

	m_Sweep.setSectionWidth(m_dSectionWidth);
	m_Sweep.setSectionHeight(m_dSectionHeight);
	m_Sweep.setSectionType(m_nSectionType);
	m_Sweep.setIsClosed(m_bIsClosed);
	m_Sweep.setMaterialName("Default");
}

void ToolLayoutSweepDemo::__createSectionData(GePoint3d ptFirst, GePoint3d ptSecond)
{
	double dWidth = fabs(ptSecond.x - ptFirst.x);
	double dHeight = fabs(ptSecond.y - ptFirst.y);

	if (dWidth < 1.0)
		dWidth = 800.0;

	if (dHeight < 1.0)
		dHeight = 600.0;

	m_dSectionWidth = dWidth;
	m_dSectionHeight = dHeight;

	BPPlacement placementNew = m_Sweep.getPlacement();
	placementNew.setOrigin(ptFirst);

	m_Sweep.setPlacement(placementNew);
	m_Sweep.setPathLength(m_dPathLength);

	// 截面模式下也保存当前路径类型，避免数据缺字段
	m_Sweep.setPathType(m_nPathType);

	m_Sweep.setSectionWidth(m_dSectionWidth);
	m_Sweep.setSectionHeight(m_dSectionHeight);
	m_Sweep.setSectionType(m_nSectionType);
	m_Sweep.setIsClosed(m_bIsClosed);
	m_Sweep.setMaterialName("Default");
}

void ToolLayoutSweepDemo::__addSweep(PModelId modelId)
{
	BPProjectP pProject = BPApplication::getInstance().getProjectManager()->getMainProject();
	if (pProject == nullptr)
		return;

	if (SUCCESS != m_Sweep.addToProject(*pProject, modelId))
	{
		AfxMessageBox(L"无法添加 SweepDemo，请检查 Schema 定义。");
		return;
	}

	BPUserInputManager::outPutPromptToCommandBar(
		Utf8String(L"SweepDemo 已布置"));
}

// 工具创建函数
BPTool* CreateSweepDemoTool()
{
	ToolLayoutSweepDemo* tool = new ToolLayoutSweepDemo();
	return tool;
}

// 注册命令
AutoDoRegisterFunctionsBegin
BPToolsManager::registerTool("layoutSweepDemo", &CreateSweepDemoTool);
AutoDoRegisterFunctionsEnd;