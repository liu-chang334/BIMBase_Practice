#include "stdafx.h"
#include "ToolLayoutSweepDemo.h"
#include "DlgLayoutSweepDemo.h"

using namespace DemoObject;

static DlgLayoutSweepDemo* s_pSweepDlg;

ToolLayoutSweepDemo::ToolLayoutSweepDemo()
{
	m_eLayoutWay = PathMode;
	m_bSectionWorkPlaneActive = false;
	__resetInputState();
}

ToolLayoutSweepDemo::~ToolLayoutSweepDemo()
{
	if (s_pSweepDlg != nullptr)
		s_pSweepDlg->ShowWindow(SW_HIDE);
}

void ToolLayoutSweepDemo::_onPostInstall()
{
	T_Super::_onPostInstall();
	PBBimModuleResourceOverride resOverride;
	if (s_pSweepDlg == nullptr)
	{
		CView* pView = ((CFrameWnd*)(AfxGetApp()->m_pMainWnd))->GetActiveFrame()->GetActiveView();
		s_pSweepDlg = new DlgLayoutSweepDemo;
		s_pSweepDlg->Create(DlgLayoutSweepDemo::IDD, pView);
		s_pSweepDlg->ShowWindow(SW_SHOW);
	}
	else
	{
		s_pSweepDlg->ShowWindow(SW_SHOW);
	}
	__syncDialogOptions();

	BPSnap::getInstance().enableLocate(false);
	BPSnap::getInstance().enableSnap(true);
	// 打开平台输入/追踪器，支持键盘输入精确点。
	showInputDlg(true);
	setToolPrompt(L"路径布置点选起点/中点/终点；截面布置点选中心点和半径点");
	__setTracer();
	PBMessageCenter::Send(PBBim_MESSAGE_ToolPrompt, Utf8String(L"扫掠体：路径布置三点完成；截面布置先点中心点，再点半径点").c_str());
}

void ToolLayoutSweepDemo::_onRestartTool()
{
	ToolLayoutSweepDemo* newTool = new ToolLayoutSweepDemo();
	newTool->installTool();
}

bool ToolLayoutSweepDemo::_onDataButton(BPBaseButtonEventCP ev)
{
	if (ev == nullptr)
		return false;
	__syncDialogOptions();
	GePoint3d ptCur = *ev->getPoint();
	__appendCurrentPoint(ptCur);
	if (m_eLayoutWay == PathMode)
	{
		if (m_pathPoints.size() < 3)
			return false;
		// schema 只持久化起点/中点/终点，路径布置点满三个后立即生成一个扫掠体。
		BPModelP pModel = ev->getViewport()->getTargetModel();
		if (pModel == nullptr)
			return false;
		SweepDemo sweep;
		__initSweepData(sweep, m_pathPoints, std::vector<GePoint3d>());
		__addSweep(sweep, pModel->getModelId());
		__resetInputState();
		return true;
	}
	else if (m_eLayoutWay == SectionMode)
	{
		if (m_sectionPoints.size() < 2)
			return false;
		// 截面布置只保存半径，第一点作为中心、第二点作为半径点，点满即可生成默认直线扫掠体。
		BPModelP pModel = ev->getViewport()->getTargetModel();
		if (pModel == nullptr)
			return false;
		SweepDemo sweep;
		__initSweepData(sweep, __createDefaultSectionPath(m_sectionPoints), m_sectionPoints);
		__addSweep(sweep, pModel->getModelId());
		__resetInputState();
		return true;
	}
	return true;
}

bool ToolLayoutSweepDemo::_onResetButton(BPBaseButtonEventCP ev)
{
	if (ev == nullptr)
	{
		_exitTool();
		return true;
	}

	BPModelP pModel = ev->getViewport()->getTargetModel();
	if (pModel == nullptr)
		return false;

	// 右键结束时，路径布置要求至少两个路径点；截面布置则用截面中心自动补一段默认路径，保证可以立即生成实体。
	if (m_eLayoutWay == PathMode && m_pathPoints.size() >= 2)
	{
		SweepDemo sweep;
		__initSweepData(sweep, m_pathPoints, std::vector<GePoint3d>());
		__addSweep(sweep, pModel->getModelId());
		__resetInputState();
		return true;
	}
	if (m_eLayoutWay == SectionMode && m_sectionPoints.size() >= 2)
	{
		SweepDemo sweep;
		__initSweepData(sweep, __createDefaultSectionPath(m_sectionPoints), m_sectionPoints);
		__addSweep(sweep, pModel->getModelId());
		__resetInputState();
		return true;
	}

	_exitTool();
	return true;
}

void ToolLayoutSweepDemo::_onDynamicFrame(BPBaseButtonEventCP ev)
{
	if (ev == nullptr)
		return;
	__syncDialogOptions();
	GePoint3d ptDynamic = *ev->getPoint();
	__drawDynamics(ev, ptDynamic);
}

bool ToolLayoutSweepDemo::_onModelMotion(BPBaseButtonEventCP)
{
	if (!getDynamicsStarted())
		_beginDynamics();
	return true;
}

void ToolLayoutSweepDemo::_onUserInput(const wchar_t* str, BPBaseButtonEventCP ev)
{
	CString msg = L"扫掠体追踪器输入：";
	msg += str == nullptr ? L"" : str;
	__sendMessage(msg);
}

bool ToolLayoutSweepDemo::_onKeyTransition(bool wentDown, ::p3d::platform::P3DVirtualKey key, bool shiftIsDown, bool ctrlIsDown)
{
	if (!wentDown)
		return true;
	if (key == ::p3d::platform::P3DVirtualKey::Left || key == ::p3d::platform::P3DVirtualKey::Right)
		__setLayoutWay(PathMode);
	else if (key == ::p3d::platform::P3DVirtualKey::Up || key == ::p3d::platform::P3DVirtualKey::Down)
		__setLayoutWay(SectionMode);
	return true;
}

void ToolLayoutSweepDemo::_exitTool()
{
	// 工具退出时恢复平台默认输入状态，避免自定义追踪器和临时工作平面影响后续命令。
	showInputDlg(false);
	Tracer::TracerProxy::SetTracerType(Tracer::eTracerType::NORMAL);
	BPTempUcsMngr::deactivate();
	m_bSectionWorkPlaneActive = false;
	__resetInputState();
	T_Super::_exitTool();
}

void ToolLayoutSweepDemo::__syncDialogOptions()
{
	if (s_pSweepDlg == nullptr)
		return;
	__setLayoutWay((SweepLayoutWay)s_pSweepDlg->m_nInputWay);
}

void ToolLayoutSweepDemo::__setLayoutWay(SweepLayoutWay layoutWay)
{
	if (layoutWay != PathMode && layoutWay != SectionMode)
		layoutWay = PathMode;
	if (m_eLayoutWay != layoutWay)
	{
		// 切换“路径布置/截面布置”时清掉上一种模式的临时点，避免右键完成时误用旧路径或旧截面。
		__resetInputState();
	}
	m_eLayoutWay = layoutWay;
	if (s_pSweepDlg != nullptr && s_pSweepDlg->m_nInputWay != (int)m_eLayoutWay)
	{
		s_pSweepDlg->m_nInputWay = (int)m_eLayoutWay;
		s_pSweepDlg->updateUI();
	}
	if (m_eLayoutWay == SectionMode && !m_bSectionWorkPlaneActive)
	{
		// 截面点需要落在当前工作平面上，进入截面模式时主动激活临时 UCS。
		BPTempUcsMngr::activate();
		m_bSectionWorkPlaneActive = true;
	}
	else if (m_eLayoutWay == PathMode && m_bSectionWorkPlaneActive)
	{
		// 路径布置使用模型坐标/捕捉点，离开截面模式时关闭临时工作平面，避免点位被截面 UCS 影响。
		BPTempUcsMngr::deactivate();
		m_bSectionWorkPlaneActive = false;
	}
}

void ToolLayoutSweepDemo::__resetInputState()
{
	m_pathPoints.clear();
	m_sectionPoints.clear();
}

// 复用示例中的自定义追踪器，提供距离、角度、高度和坐标输入。
void ToolLayoutSweepDemo::__setTracer()
{
	m_tracerEv.m_u8RgId = "Tracer.SecDevCustom";
	m_tracerEv.m_bShowCoordBtn = true;
	m_tracerEv.m_bCoordBtnWork = true;
	m_tracerEv.m_Type2HR.insert(make_pair((UINT)TracerCusFunDemo::eStateType::TRACER_DEMO, make_pair(3, 6)));
	m_tracerEv.m_etype = (UINT)TracerCusFunDemo::eStateType::TRACER_DEMO;
	Tracer::TracerProxy::SetCurEvState(m_tracerEv);
	Tracer::TracerProxy::SetTracerType(Tracer::eTracerType::CUSTOM);
}

void ToolLayoutSweepDemo::__appendCurrentPoint(GePoint3dCR pt)
{
	if (m_eLayoutWay == PathMode && !m_pathPoints.empty() && m_pathPoints.back().almostEqual(pt))
		return;
	if (m_eLayoutWay == SectionMode)
	{
		// 截面布置采用“中心点 + 半径点”：第一点确定截面中心，第二点确定圆截面半径。
		m_sectionPoints.push_back(__toWorkPlaneSectionPoint(pt));
		return;
	}
	m_pathPoints.push_back(pt);
}

GePoint3d ToolLayoutSweepDemo::__toWorkPlaneSectionPoint(GePoint3dCR pt) const
{
	GePoint3d ucsOrigin = GePoint3d::createByZero();
	BPTempUcsMngr::getOrigin(ucsOrigin);
	GeRotMatrix ucsRotation = GeRotMatrix::createIdentityMatrix();
	BPTempUcsMngr::getRotation(ucsRotation);

	GePoint3d localPt = pt - ucsOrigin;
	// 与追踪器一致：世界点减去 UCS 原点后，使用 UCS 矩阵得到工作平面局部坐标。
	GeTransform ucsTransform = GeTransform::create(ucsRotation);
	localPt = GePoint3d::createByTransform(ucsTransform, localPt);
	return GePoint3d::create(localPt.x, localPt.y, 0);
}

GePoint3d ToolLayoutSweepDemo::__toWorldPlaneSectionPoint(GePoint3dCR localPt) const
{
	GePoint3d ucsOrigin = GePoint3d::createByZero();
	BPTempUcsMngr::getOrigin(ucsOrigin);
	GeRotMatrix ucsRotation = GeRotMatrix::createIdentityMatrix();
	BPTempUcsMngr::getRotation(ucsRotation);
	// 局部截面点还原到世界坐标时使用逆矩阵，再加回 UCS 原点。
	ucsRotation.inverse();
	GeTransform ucsTransform = GeTransform::create(ucsRotation);
	GePoint3d worldOffset = GePoint3d::createByTransform(ucsTransform, localPt);
	return ucsOrigin + GeVec3d::create(worldOffset.x, worldOffset.y, worldOffset.z);
}

GePoint3d ToolLayoutSweepDemo::__getSectionCenterPoint(std::vector<GePoint3d> const& sectionPoints) const
{
	if (sectionPoints.empty())
		return GePoint3d::createByZero();
	return sectionPoints.front();
}

double ToolLayoutSweepDemo::__getSectionRadius(std::vector<GePoint3d> const& sectionPoints) const
{
	if (sectionPoints.size() < 2)
		return 0.0;
	GePoint3d centerPt = __getSectionCenterPoint(sectionPoints);
	double maxRadius = 0.0;
	for (size_t i = 1; i < sectionPoints.size(); ++i)
	{
		double dx = sectionPoints[i].x - centerPt.x;
		double dy = sectionPoints[i].y - centerPt.y;
		double radius = sqrt(dx * dx + dy * dy);
		if (radius > maxRadius)
			maxRadius = radius;
	}
	return maxRadius;
}

std::vector<GePoint3d> ToolLayoutSweepDemo::__createDefaultSectionPath(std::vector<GePoint3d> const& sectionPoints) const
{
	std::vector<GePoint3d> defaultPath;
	GePoint3d sectionCenter = __toWorldPlaneSectionPoint(__getSectionCenterPoint(sectionPoints));
	GeVec3d vecZ = __getWorkPlaneNormal();
	// 截面布置没有路径输入，按工作平面法向生成一条固定长度的直线路径。
	defaultPath.push_back(sectionCenter);
	defaultPath.push_back(sectionCenter + vecZ * 3000);
	return defaultPath;
}

GeVec3d ToolLayoutSweepDemo::__getWorkPlaneNormal() const
{
	GeRotMatrix ucsRotation = GeRotMatrix::createIdentityMatrix();
	BPTempUcsMngr::getRotation(ucsRotation);
	GeVec3d vecX = GeVec3d::create(1, 0, 0), vecY = GeVec3d::create(0, 1, 0), vecZ = GeVec3d::create(0, 0, 1);
	ucsRotation.getRows(vecX, vecY, vecZ);
	if (vecZ.normalize() < 1.0e-8)
		vecZ = GeVec3d::create(0, 0, 1);
	return vecZ;
}

// 将当前交互点列写入业务对象；没有自定义截面时使用 SweepDemo 默认圆形截面。
void ToolLayoutSweepDemo::__initSweepData(SweepDemoR sweep, std::vector<GePoint3d> const& pathPoints, std::vector<GePoint3d> const& sectionPoints) const
{
	sweep.setPathPointArray(pathPoints);
	if (sectionPoints.size() >= 2)
	{
		// schema 只保存半径，因此截面布置明确为“中心点 + 半径点”，避免用多个远点求平均导致半径异常放大。
		double radius = __getSectionRadius(sectionPoints);
		if (radius > 1.0e-6)
			sweep.setSectionRadius(radius);
	}
}

void ToolLayoutSweepDemo::__addSweep(SweepDemoR sweep, PModelId modelId)
{
	BPProjectP pProject = BPApplication::getInstance().getProjectManager()->getMainProject();
	if (pProject == nullptr)
		return;
	if (SUCCESS != sweep.addToProject(*pProject, modelId))
	{
		AfxMessageBox(L"Can not add sweep to project!");
		return;
	}
	__applyEntitySymbology(sweep, *pProject, modelId);
}

// 动态预览使用临时点列，不写入工程；点数满足当前布置方式后才创建正式对象。
void ToolLayoutSweepDemo::__drawDynamics(BPBaseButtonEventCP ev, GePoint3dCR ptDynamic)
{
	std::vector<GePoint3d> pathPoints = m_pathPoints;
	std::vector<GePoint3d> sectionPoints = m_sectionPoints;
	if (m_eLayoutWay == PathMode && pathPoints.size() >= 1)
		pathPoints.push_back(ptDynamic);
	else if (m_eLayoutWay == SectionMode && sectionPoints.size() >= 1)
	{
		sectionPoints.push_back(__toWorkPlaneSectionPoint(ptDynamic));
		if (pathPoints.size() < 2 && sectionPoints.size() >= 2)
		{
			// 动态预览同样按中心点和当前半径点生成默认路径，保证预览位置和最终入库位置一致。
			pathPoints = __createDefaultSectionPath(sectionPoints);
		}
	}
	else
		return;

	if (pathPoints.size() < 2)
		return;
	SweepDemo sweep;
	__initSweepData(sweep, pathPoints, sectionPoints);

	BPModelP pModel = ev->getViewport()->getTargetModel();
	if (pModel == nullptr)
		return;
	BPProjectP pProject = pModel->getBPProject();
	if (pProject == nullptr)
		return;
	PModelId curModelId = pModel->getModelId();
	BPGraphicsPtr ptrGraphics = sweep.createPhysicalGraphics(*pProject, curModelId, true);
	if (!ptrGraphics.isValid())
		return;
	ptrGraphics->finish();

	BPRedrawEntitys redrawElems;
	redrawElems.setDrawMode(BPDrawMode::enTempDraw);
	redrawElems.setDrawPurpose(BPDrawPurpose::enDynamics);
	redrawElems.setDynamicsViews(ev->getViewport());
	redrawElems.doRedraw(ptrGraphics->getEntityR());
}

// addToProject 后根据对象持久化颜色和线宽恢复图元显示样式。
void ToolLayoutSweepDemo::__applyEntitySymbology(SweepDemoCR sweep, BPProjectR project, PModelId modelId)
{
	BPDataKey key = sweep.getDataKey();
	BPEntityId entityId = BPEntityUtil::getPrimaryEntityWithData(project, key, modelId);
	BPEntity entity(entityId, project);
	BPGraphicsPtr ptrGraphic = BPGraphics::getGraphicsFromEntity(entity);
	if (ptrGraphic.isNull())
		return;

	BPColorDef colorDef(sweep.getColorRed(), sweep.getColorGreen(), sweep.getColorBlue());
	BPSymbology sys = ptrGraphic->getSymbology();
	sys.color = BPColorUtil::getEntityColor(colorDef, project, true);
	int lineWeight = (int)sweep.getLineWeight();
	if (lineWeight < 0) lineWeight = 0;
	if (lineWeight > 64) lineWeight = 64;
	sys.weight = (UInt32)lineWeight;
	ptrGraphic->setSymbologySource(BPSymbologySource::enEntity);
	ptrGraphic->setSymbology(sys);
	ptrGraphic->updateEntityWithGraphics(&entity);
}

void ToolLayoutSweepDemo::__sendMessage(const CString& msg)
{
	PBMessageCenter::Send(P3DApi::P3DApplication::JsonMessage(PBBim_MESSAGE_ToolPrompt, Utf8String(msg).c_str()));
}

void ToolLayoutSweepDemo::_onTracerTabEvent(const Tracer::TracerInfo& info) { __sendMessage(L"扫掠体追踪器 Tab"); }
void ToolLayoutSweepDemo::_onTracerEditedChanged(const Tracer::TracerInfo& info, int nSelId) { __sendMessage(L"扫掠体追踪器编辑值变化"); }
void ToolLayoutSweepDemo::_onTracerSureBtnClick(const Tracer::TracerInfo& info) { __sendMessage(L"扫掠体追踪器确认"); }
void ToolLayoutSweepDemo::_onTracerCancelBtnClick() { __sendMessage(L"扫掠体追踪器取消"); }
void ToolLayoutSweepDemo::_onTracerCoordBtnClick(const Tracer::TracerInfo& info) { __sendMessage(L"扫掠体追踪器坐标按钮"); }
void ToolLayoutSweepDemo::_onTracerEnterEdit() { __sendMessage(L"进入扫掠体追踪器编辑"); }
void ToolLayoutSweepDemo::_onTracerExitEdit() { __sendMessage(L"退出扫掠体追踪器编辑"); }

BPTool* CreateSweepDemoTool()
{
	ToolLayoutSweepDemo* tool = new ToolLayoutSweepDemo();
	return tool;
}

AutoDoRegisterFunctionsBegin
BPToolsManager::registerTool("layoutSweepDemo", &CreateSweepDemoTool);
AutoDoRegisterFunctionsEnd
