#include "stdafx.h"
#include "ToolLayoutSweepDemo.h"
#include "DlgLayoutCubeDemo.h"
#include "SweepDemo.h"

// 复用课程中已有的布置对话框，只改显示文字和单选项含义。
static DlgLayoutCubeDemo* s_sweepLayoutDlg;

ToolLayoutSweepDemo::ToolLayoutSweepDemo()
{
	m_eLayoutWay = SweepLayoutWay::Path;
	m_defaultLength = 3000.0;
	m_sectionRadius = 300.0;
	m_colorRed = 255;
	m_colorGreen = 140;
	m_colorBlue = 0;
	m_lineWeight = 5;
	m_showPath = true;
}

ToolLayoutSweepDemo::~ToolLayoutSweepDemo()
{
	__deactivateSectionWorkPlane();
	if (s_sweepLayoutDlg != nullptr)
		s_sweepLayoutDlg->ShowWindow(SW_HIDE);
}

void ToolLayoutSweepDemo::_onPostInstall()
{
	T_Super::_onPostInstall();

	PBBimModuleResourceOverride resOverride;
	if (s_sweepLayoutDlg == nullptr)
	{
		// 第一次执行命令时创建对话框；后续再次执行只显示同一个对话框实例。
		CView* pView = ((CFrameWnd*)(AfxGetApp()->m_pMainWnd))->GetActiveFrame()->GetActiveView();
		s_sweepLayoutDlg = new DlgLayoutCubeDemo;
		s_sweepLayoutDlg->Create(DlgLayoutCubeDemo::IDD, pView);
		s_sweepLayoutDlg->m_nInputWay = 0;
		__updateDialogText();
		s_sweepLayoutDlg->ShowWindow(SW_SHOW);
	}
	else
	{
		s_sweepLayoutDlg->ShowWindow(SW_SHOW);
		__updateDialogText();
	}

	__readLayoutWay();
	// 布置对象时开启捕捉，便于选中已有模型上的点。
	BPSnap::getInstance().enableLocate(false);
	BPSnap::getInstance().enableSnap(true);

	showInputDlg(true);
	setToolPrompt(L"layoutSweepDemo");
	__setTracer();
	__sendMessage(L"Select sweep path start point");
}

void ToolLayoutSweepDemo::_onRestartTool()
{
	ToolLayoutSweepDemo* newTool = new ToolLayoutSweepDemo();
	newTool->installTool();
}

bool ToolLayoutSweepDemo::_onDataButton(BPBaseButtonEventCP ev)
{
	if (ev == nullptr || ev->getViewport() == nullptr)
		return false;

	// 每次点击前都读一次对话框，保证用户中途切换方式后工具能立刻响应。
	__readLayoutWay();

	GePoint3d ptCur = *ev->getPoint();
	::BIMBase::PModelId curModelId = ev->getViewport()->getTargetModel()->getModelId();
	// m_vctPts 是本次交互的点缓存。
	// Path 模式需要 2 个点；Section 模式需要 3 个点。
	m_vctPts.push_back(ptCur);

	if (m_eLayoutWay == SweepLayoutWay::Path)
	{
		if (m_vctPts.size() == 1)
		{
			// 第一次点击只记录起点，等待第二次点击终点。
			__sendMessage(L"Select sweep path end point");
			return false;
		}

		// 第二次点击拿到终点，使用默认半径直接创建扫掠体。
		__createSweepData(m_vctPts[0], m_vctPts[1], m_sectionRadius);
		__addSweep(curModelId);
	}
	else
	{
		if (m_vctPts.size() == 1)
		{
			// Section 模式前两次点击仍然是在定义扫掠路径。
			__sendMessage(L"Select sweep path end point");
			return false;
		}

		if (m_vctPts.size() == 2)
		{
			// 路径确定后，把工作平面切到路径横截面上，让第三点用于指定圆半径。
			__createSweepData(m_vctPts[0], m_vctPts[1], m_sectionRadius);
			__prepareSectionWorkPlane();
			__sendMessage(L"Select circular section radius point on work plane");
			return false;
		}

		if (m_vctPts.size() == 3)
		{
			// 第三点只用于测半径，最终仍以起点、终点、半径三个参数创建对象。
			m_sectionRadius = __measureSectionRadius(m_vctPts[2]);
			__createSweepData(m_vctPts[0], m_vctPts[1], m_sectionRadius);
			__addSweep(curModelId);
			__deactivateSectionWorkPlane();
			BPViewportP pViewPort = BPViewManager::getInstance().getActivedViewport();
			if (pViewPort != nullptr)
				pViewPort->updateView();
			return true;
		}
	}

	BPViewportP pViewPort = BPViewManager::getInstance().getActivedViewport();
	if (pViewPort != nullptr)
		pViewPort->updateView();

	return true;
}

bool ToolLayoutSweepDemo::_onResetButton(BPBaseButtonEventCP ev)
{
	__deactivateSectionWorkPlane();
	_exitTool();
	return true;
}

void ToolLayoutSweepDemo::_onDynamicFrame(BPBaseButtonEventCP ev)
{
	if (ev == nullptr || ev->getViewport() == nullptr)
		return;

	__readLayoutWay();

	if (m_vctPts.empty())
		return;

	GePoint3d ptDynamic = *ev->getPoint();
	BPProjectP pProject = ev->getViewport()->getTargetModel()->getBPProject();
	::BIMBase::PModelId curModelId = ev->getViewport()->getTargetModel()->getModelId();

	if (m_eLayoutWay == SweepLayoutWay::Path)
	{
		if (m_vctPts.size() != 1)
			return;
		// Path 模式动态预览：起点固定，鼠标当前位置作为临时终点。
		__createSweepData(m_vctPts[0], ptDynamic, m_sectionRadius);
	}
	else
	{
		if (m_vctPts.size() == 1)
		{
			// Section 模式第一阶段动态预览路径。
			__createSweepData(m_vctPts[0], ptDynamic, m_sectionRadius);
		}
		else if (m_vctPts.size() == 2)
		{
			// Section 模式第二阶段动态预览半径变化。
			__createSweepData(m_vctPts[0], m_vctPts[1], __measureSectionRadius(ptDynamic));
		}
		else
		{
			return;
		}
	}

	BPGraphicsPtr ptrGraphics = m_Sweep.createPhysicalGraphics(*pProject, curModelId, true);
	if (!ptrGraphics.isValid())
		return;

	// createPhysicalGraphics 生成的是本地坐标图形，需要再乘上对象 placement 才能显示到正确位置。
	BPGraphicsUtils::transformPhysicalGraphics(*ptrGraphics, m_Sweep.getPlacement().toTransform());
	ptrGraphics->finish();

	BPRedrawEntitys redrawElems;
	redrawElems.setDrawMode(BPDrawMode::enTempDraw);
	redrawElems.setDrawPurpose(BPDrawPurpose::enDynamics);
	redrawElems.setDynamicsViews(ev->getViewport());
	redrawElems.doRedraw(ptrGraphics->getEntityR());
}

bool ToolLayoutSweepDemo::_onModelMotion(BPBaseButtonEventCP ev)
{
	if (!getDynamicsStarted())
		_beginDynamics();
	return true;
}

bool ToolLayoutSweepDemo::_onKeyTransition(bool wentDown, ::p3d::platform::P3DVirtualKey key, bool shiftIsDown, bool ctrlIsDown)
{
	// 方向键提供一个不依赖鼠标点击对话框的切换方式。
	// 切换模式时清空已选点，避免旧模式的点误用于新模式。
	switch (key)
	{
	case ::p3d::platform::P3DVirtualKey::Left:
	case ::p3d::platform::P3DVirtualKey::Right:
		m_eLayoutWay = SweepLayoutWay::Path;
		m_vctPts.clear();
		__deactivateSectionWorkPlane();
		break;
	case ::p3d::platform::P3DVirtualKey::Up:
	case ::p3d::platform::P3DVirtualKey::Down:
		m_eLayoutWay = SweepLayoutWay::Section;
		m_vctPts.clear();
		__deactivateSectionWorkPlane();
		break;
	default:
		break;
	}

	if (s_sweepLayoutDlg != nullptr)
	{
		s_sweepLayoutDlg->m_nInputWay = (int)m_eLayoutWay;
		s_sweepLayoutDlg->updateUI();
		__updateDialogText();
	}

	__sendMessage(m_eLayoutWay == SweepLayoutWay::Path
		? L"Select sweep path start point"
		: L"Select sweep path start point, then choose section points");

	return true;
}

void ToolLayoutSweepDemo::__addSweep(PModelId modelId)
{
	BPProjectP pProject = BPApplication::getInstance().getProjectManager()->getMainProject();
	if (pProject == nullptr)
		return;

	// addToProject 会触发 SweepDemo::_copyToData 和 _createPhysicalGraphics。
	if (SUCCESS != m_Sweep.addToProject(*pProject, modelId))
	{
		AfxMessageBox(L"Can not add SweepDemo to project. Please check SweepDemo schema.");
		m_vctPts.clear();
		return;
	}

	BPDataKey key = m_Sweep.getDataKey();
	BPEntityId entityId = BPEntityUtil::getPrimaryEntityWithData(*pProject, key, modelId);
	BPEntity entity(entityId, *pProject);

	// 这里再同步一次图形显示属性，确保实体颜色/线宽和业务属性一致。
	BPGraphicsPtr ptrGraphic = BPGraphics::getGraphicsFromEntity(entity);
	if (!ptrGraphic.isNull())
	{
		BIMBase::BPColorDef colorDef(m_Sweep.getColorRed(), m_Sweep.getColorGreen(), m_Sweep.getColorBlue());
		UInt32 nColor = BPColorUtil::getEntityColor(colorDef, *pProject, true);
		BPSymbology symbology;
		symbology.color = nColor;
		symbology.weight = (UInt32)m_Sweep.getLineWeight();
		symbology.style = 0;

		ptrGraphic->setSymbologySource(BPSymbologySource::enEntity);
		ptrGraphic->setSymbology(symbology);
		ptrGraphic->updateEntityWithGraphics(&entity);
	}

	m_vctPts.clear();
	__sendMessage(L"Select sweep path start point");
}

void ToolLayoutSweepDemo::__createSweepData(GePoint3d const& ptStart, GePoint3d const& ptEnd, double sectionRadius)
{
	if (ptStart.distance(ptEnd) < 1.0)
	{
		// 动态阶段鼠标点可能和起点重合，给一个临时终点避免零长度对象。
		GePoint3d ptDefaultEnd = GePoint3d::create(ptStart.x + m_defaultLength, ptStart.y, ptStart.z);
		m_Sweep.setPathByPoints(ptStart, ptDefaultEnd);
	}
	else
	{
		m_Sweep.setPathByPoints(ptStart, ptEnd);
	}

	m_Sweep.setObjectName(L"SweepDemo");
	m_Sweep.setSectionRadius(sectionRadius);
	m_Sweep.setColorRed(m_colorRed);
	m_Sweep.setColorGreen(m_colorGreen);
	m_Sweep.setColorBlue(m_colorBlue);
	m_Sweep.setLineWeight(m_lineWeight);
	m_Sweep.setShowPath(m_showPath);
}

void ToolLayoutSweepDemo::__prepareSectionWorkPlane()
{
	// 读取当前扫掠体的放置矩阵，得到路径方向 vecX 和截面平面方向 vecY/vecZ。
	GeTransform curTm = m_Sweep.getPlacement().toTransform();
	GePoint3d ptOri;
	GeVec3d vecX, vecY, vecZ;
	curTm.getOriginAndVectors(ptOri, vecX, vecY, vecZ);
	vecX.normalize();
	vecY.normalize();
	vecZ.normalize();

	// 临时 UCS 的 X/Y 轴使用扫掠体本地 Y/Z 轴，
	// 这样当前工作平面正好就是圆形截面所在平面。
	GeRotMatrix rot = GeRotMatrix::createIdentityMatrix();
	rot.setByColumnVectors(vecY, vecZ, vecX);
	BPTempUcsMngr::activate();
	BPTempUcsMngr::setOrigin(ptOri);
	BPTempUcsMngr::setRotation(rot, true);
	BPTempUcsMngr::setRectangle();
}

void ToolLayoutSweepDemo::__deactivateSectionWorkPlane()
{
	if (BPTempUcsMngr::isActive())
		BPTempUcsMngr::deactivate();
}

double ToolLayoutSweepDemo::__measureSectionRadius(GePoint3d const& pt) const
{
	// 半径按本地 Y 方向测量，保证用户在横截面平面内点选时得到稳定半径。
	GeTransform curTm = m_Sweep.getPlacement().toTransform();
	GePoint3d ptOri;
	GeVec3d vecX, vecY, vecZ;
	curTm.getOriginAndVectors(ptOri, vecX, vecY, vecZ);
	vecY.normalize();

	GeVec3d vecMeasure = pt - ptOri;
	double radius = fabs(vecMeasure * vecY);
	return max(1.0, radius);
}

void ToolLayoutSweepDemo::__readLayoutWay()
{
	if (s_sweepLayoutDlg == nullptr)
		return;

	int inputWay = s_sweepLayoutDlg->m_nInputWay;
	if (inputWay > 1)
		inputWay = 0;

	SweepLayoutWay newWay = (SweepLayoutWay)inputWay;
	if (newWay != m_eLayoutWay)
	{
		// 模式切换后原来已经点过的点不再可靠，需要重新开始交互。
		m_vctPts.clear();
		__deactivateSectionWorkPlane();
	}
	m_eLayoutWay = newWay;
}

void ToolLayoutSweepDemo::__updateDialogText()
{
	if (s_sweepLayoutDlg == nullptr || !::IsWindow(s_sweepLayoutDlg->GetSafeHwnd()))
		return;

	s_sweepLayoutDlg->SetWindowText(L"扫掠体布置");
	if (s_sweepLayoutDlg->GetDlgItem(IDC_RADIO_ONE_PT) != nullptr)
		s_sweepLayoutDlg->GetDlgItem(IDC_RADIO_ONE_PT)->SetWindowText(L"指定路径");
	if (s_sweepLayoutDlg->GetDlgItem(IDC_RADIO_TWO_PT) != nullptr)
		s_sweepLayoutDlg->GetDlgItem(IDC_RADIO_TWO_PT)->SetWindowText(L"指定截面");
	if (s_sweepLayoutDlg->GetDlgItem(IDC_RADIO_MULTI_PT) != nullptr)
		s_sweepLayoutDlg->GetDlgItem(IDC_RADIO_MULTI_PT)->ShowWindow(SW_HIDE);
}

void ToolLayoutSweepDemo::__setTracer()
{
	// 追踪器配置参考 SDK 示例写法，用于支持输入坐标等辅助点选能力。
	m_tracerEv.m_u8RgId = "Tracer.SecDevCustom";
	m_tracerEv.m_bShowCoordBtn = true;
	m_tracerEv.m_bCoordBtnWork = true;
	m_tracerEv.m_Type2HR.insert(make_pair((UINT)TracerCusFunDemo::eStateType::TRACER_DEMO, make_pair(3, 6)));
	m_tracerEv.m_etype = (UINT)TracerCusFunDemo::eStateType::TRACER_DEMO;
	Tracer::TracerProxy::SetCurEvState(m_tracerEv);
	Tracer::TracerProxy::SetTracerType(Tracer::eTracerType::CUSTOM);
}

void ToolLayoutSweepDemo::__sendMessage(const CString& msg)
{
	PBMessageCenter::Send(P3DApi::P3DApplication::JsonMessage(PBBim_MESSAGE_ToolPrompt, Utf8String(msg).c_str()));
}

void ToolLayoutSweepDemo::_onTracerTabEvent(const Tracer::TracerInfo& info)
{
	__sendMessage(L"Tracer tab");
}

void ToolLayoutSweepDemo::_onTracerEditedChanged(const Tracer::TracerInfo& info, int nSelId)
{
	CString msg;
	msg.Format(L"Tracer edit: %d", nSelId);
	__sendMessage(msg);
}

void ToolLayoutSweepDemo::_onTracerSureBtnClick(const Tracer::TracerInfo& info)
{
	__sendMessage(L"Tracer OK");
}

void ToolLayoutSweepDemo::_onTracerCancelBtnClick()
{
	__sendMessage(L"Tracer cancel");
}

void ToolLayoutSweepDemo::_onTracerCoordBtnClick(const Tracer::TracerInfo& info)
{
	__sendMessage(L"Tracer coordinate");
}

void ToolLayoutSweepDemo::_onTracerEnterEdit()
{
	__sendMessage(L"Tracer edit enter");
}

void ToolLayoutSweepDemo::_onTracerExitEdit()
{
	__sendMessage(L"Tracer edit exit");
}

BPTool* CreateSweepDemoTool()
{
	// 工具管理器通过这个函数创建命令实例。
	ToolLayoutSweepDemo* tool = new ToolLayoutSweepDemo();
	return tool;
}

AutoDoRegisterFunctionsBegin
// 注册命令名：BIMBase 命令行输入 layoutSweepDemo 会进入本工具。
BPToolsManager::registerTool("layoutSweepDemo", &CreateSweepDemoTool);
AutoDoRegisterFunctionsEnd
