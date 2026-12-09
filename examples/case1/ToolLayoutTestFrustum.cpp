#include "stdafx.h"
#include "TestFrustum.h"
#include "DlgLayoutTestFrustum.h"
#include "ToolLayoutTestFrustum.h"

static DlgLayoutTestFrustum* m_dlg;

ToolLayoutTestFrustum::ToolLayoutTestFrustum()
	:m_eNewLayoutWay(OnePoint),
	m_eOldLayoutWay(OnePoint),
	m_fBottomLength(100.0), m_fBottomWidth(100.0),
	m_fTopLength(200.0), m_fTopWidth(200.0),
	m_fHeight(150.0), m_nLineWidth(10),
	m_nColorR(135), m_nColorG(206), m_nColorB(235)
{}

ToolLayoutTestFrustum::~ToolLayoutTestFrustum()
{
	if (m_dlg != nullptr)
		m_dlg->ShowWindow(SW_HIDE);
}


void ToolLayoutTestFrustum::__addFrustum(PModelId modelId)
{
	BPProjectP pProject = BPApplication::getInstance().getProjectManager()->getMainProject();
	if (pProject == nullptr)
		return;

	
	//增加扩展属性
	BPExtendPropertySet extendPropertySet = m_TestFrustum.getExtendPropertySet();
	BPPropertyValue valueExtend;
	valueExtend.m_value.m_valueString = _T("123");
	valueExtend.m_type = BPPropertyValue::String;
	extendPropertySet.setSubParam(_T("扩展属性"), valueExtend);
	m_TestFrustum.setExtendPropertySet(extendPropertySet);
	


	//增加构件到工程中
	if (SUCCESS != m_TestFrustum.addToProject(*pProject, modelId))
	{
		AfxMessageBox(L"Can not add to project!");
	}

	BPDataKey key = m_TestFrustum.getDataKey();
	BPEntityId entityId = BPEntityUtil::getPrimaryEntityWithData(*pProject, key, modelId);
	BPEntity entity(entityId, *pProject);

	//添加到工程后修改颜色和线宽--------------------------------------------------------

	BPGraphicsPtr ptrGraphic = BPGraphics::getGraphicsFromEntity(entity);
	if (ptrGraphic.isNull())
		return;

	BIMBase::BPColorDef colorDef(m_nColorR, m_nColorG, m_nColorB);
	UInt32 nColor = BPColorUtil::getEntityColor(colorDef, *pProject, true);
	UInt32 nWeight = m_nLineWidth, nColor2 = 0; Int32 nStyle = 0;

	BPSymbology sys;
	sys.color = nColor;
	sys.weight = nWeight;
	sys.style = nStyle;
	ptrGraphic->setSymbologySource(BPSymbologySource::enEntity);
	ptrGraphic->setSymbology(sys);
	ptrGraphic->updateEntityWithGraphics(&entity);

}


void ToolLayoutTestFrustum::__createOnePtData(GePoint3d ptOri)
{
	BPPlacement placementNew = m_TestFrustum.getPlacement();
	placementNew.setOrigin(ptOri);

	//设置基本信息
	m_TestFrustum.setPlacement(placementNew);

	m_TestFrustum.setBottomWidth(m_fBottomWidth);
	m_TestFrustum.setBottomLength(m_fBottomLength);
	m_TestFrustum.setTopWidth(m_fTopWidth);
	m_TestFrustum.setTopLength(m_fTopLength);
	m_TestFrustum.setHeight(m_fHeight);

	__initFrustumColor();

	m_TestFrustum.setLineWidth(m_nLineWidth);

}


void ToolLayoutTestFrustum::__createTwoPtData(GePoint3d ptOri, GePoint3d ptSecond) 
{ 
	BPPlacement placementNew = m_TestFrustum.getPlacement();
	placementNew.setOrigin(ptOri);


	m_fHeight = ptSecond.z - ptOri.z;

	//设置基本信息
	m_TestFrustum.setPlacement(placementNew);

	m_TestFrustum.setBottomWidth(m_fBottomWidth);
	m_TestFrustum.setBottomLength(m_fBottomLength);
	m_TestFrustum.setTopWidth(m_fTopWidth);
	m_TestFrustum.setTopLength(m_fTopLength);
	m_TestFrustum.setHeight(m_fHeight);

	__initFrustumColor();

	m_TestFrustum.setLineWidth(m_nLineWidth);
};


void ToolLayoutTestFrustum::__initFrustumColor()
{
	m_TestFrustum.setColorR(m_nColorR);
	m_TestFrustum.setColorG(m_nColorG);
	m_TestFrustum.setColorB(m_nColorB);
}


bool ToolLayoutTestFrustum::_onDataButton(BPBaseButtonEventCP ev)
{
	//获取鼠标屏幕点击的点
	GePoint3d ptCur = *ev->getPoint();

	//获取点击点所在的工程和模型ID
	::BIMBase::PModelId curModelId = ev->getViewport()->getTargetModel()->getModelId();

	//根据LayoutWay是否变化确定是否清空m_vctPts
	if (m_eNewLayoutWay != m_eOldLayoutWay)
	{
		m_eOldLayoutWay = m_eNewLayoutWay;
		m_vctPts.clear();
	}

	int nSize = 0;
	switch (m_eNewLayoutWay)
	{
	case OnePoint:
		__createOnePtData(ptCur);
		__addFrustum(curModelId);
		break;
	case TwoPoint:
		m_vctPts.push_back(ptCur);
		if (m_vctPts.size() != 2)
			return false;
		__createTwoPtData(m_vctPts[0], m_vctPts[1]);
		__addFrustum(curModelId);
		m_vctPts.clear();
		break;
	case Multi:
		m_vctPts.push_back(ptCur);
		nSize = m_vctPts.size();
		if (nSize < 2)
			return false;
		__createTwoPtData({ m_vctPts[0].x, m_vctPts[0].y, m_vctPts[nSize - 2].z }, m_vctPts[nSize - 1]);
		__addFrustum(curModelId);
		break;
	default:
		break;
	}
	//获取当前视图，强制刷新界面
	BPViewportP pViewPort = BPViewManager::getInstance().getActivedViewport();
	if (NULL == pViewPort) return false;
	if (pViewPort)
	{
		pViewPort->updateView();
	}

	return true;
}

void ToolLayoutTestFrustum::_onDynamicFrame(BPBaseButtonEventCP ev)
{
	if (NULL == ev)
		return;

	if (m_dlg != nullptr)
		m_eNewLayoutWay = (TestFrustumLayoutWay)m_dlg->m_nInputWay;

	//获取鼠标屏幕点击的点
	GePoint3d ptDynamic = *ev->getPoint();

	//获取点击点所在的工程和模型ID
	BPProjectP pProject = ev->getViewport()->getTargetModel()->getBPProject();
	::BIMBase::PModelId curModelId = ev->getViewport()->getTargetModel()->getModelId();


	//屏幕点击点Z向高度设置为楼层标高
	int nSize = 0;
	switch (m_eNewLayoutWay)
	{
	case OnePoint:
		__createOnePtData(ptDynamic);
		break;
	case TwoPoint:
		if (m_vctPts.size() != 1)
			return;
		__createTwoPtData(m_vctPts[0], ptDynamic);
		break;
	case Multi:
		nSize = m_vctPts.size();
		if (nSize < 1)
			return;
		__createTwoPtData({ m_vctPts[0].x, m_vctPts[0].y,m_vctPts[nSize - 1].z }, ptDynamic);
		break;
	default:
		break;
	}


	//根据构造的数据随着鼠标移动动态显示构件
	BPGraphicsPtr ptrGraphics;
	ptrGraphics = m_TestFrustum.createPhysicalGraphics(*pProject, curModelId, true);

	if (!ptrGraphics.isValid())
		return;

	BPGraphicsUtils::transformPhysicalGraphics(*ptrGraphics, m_TestFrustum.getPlacement().toTransform());
	ptrGraphics->finish();

	BPRedrawEntitys redrawElems;
	redrawElems.setDrawMode(BPDrawMode::enTempDraw);
	redrawElems.setDrawPurpose(BPDrawPurpose::enDynamics);
	redrawElems.setDynamicsViews(ev->getViewport());
	redrawElems.doRedraw(ptrGraphics->getEntityR());
	}


bool ToolLayoutTestFrustum::_onResetButton(BPBaseButtonEventCP)
{
	//点击右键退出工具
	_exitTool();
	return true;
}

void ToolLayoutTestFrustum::_onRestartTool()
{
	//重启工具
	ToolLayoutCubeDemo* newTool = new ToolLayoutCubeDemo();
	newTool->installTool();
}

bool ToolLayoutTestFrustum::_onModelMotion(BPBaseButtonEventCP ev)
{
	//如果动态没有开启则开启动态，这样才可以进入_OnDynamicFrame函数
	if (!getDynamicsStarted())
		_beginDynamics();
	return true;
}

void ToolLayoutTestFrustum::_onPostInstall()
{
	//调用基类
	T_Super::_onPostInstall();

	PBBimModuleResourceOverride resOverride;


	if (m_dlg == nullptr)
	{
		CView* pView = ((CFrameWnd*)(AfxGetApp()->m_pMainWnd))->GetActiveFrame()->GetActiveView();
		m_dlg = new DlgLayoutTestFrustum;
		m_dlg->Create(DlgLayoutTestFrustum::IDD, pView);
		m_dlg->ShowWindow(SW_SHOW);
		m_eNewLayoutWay = (TestFrustumLayoutWay)m_dlg->m_nInputWay;
	}
	else
		m_dlg->ShowWindow(SW_SHOW);

	//打开捕捉
	BPSnap::getInstance().enableLocate(false);
	BPSnap::getInstance().enableSnap(true);
}

bool ToolLayoutTestFrustum::_onKeyTransition(bool wentDown, ::p3d::platform::P3DVirtualKey key, bool shiftIsDown, bool ctrlIsDown)
{
	//设置 左右键：单点布置   上下键：两点绘制
	switch (key)
	{
	case ::p3d::platform::P3DVirtualKey::Left:
	case ::p3d::platform::P3DVirtualKey::Right:
		m_eNewLayoutWay = TestFrustumLayoutWay::OnePoint;
		break;
	case ::p3d::platform::P3DVirtualKey::Up:
	case ::p3d::platform::P3DVirtualKey::Down:
		m_eNewLayoutWay = TestFrustumLayoutWay::TwoPoint;
		break;
	}

	if (m_dlg != nullptr)
	{
		m_dlg->m_nInputWay = (int)m_eNewLayoutWay;
		m_dlg->updateUI();
	}


	return true;
}









BPTool* CreateTestFrustumTool()
{
	ToolLayoutTestFrustum* tool = new ToolLayoutTestFrustum();
	return tool;
}

AutoDoRegisterFunctionsBegin
BPToolsManager::registerTool("layoutTestFrustum", &CreateTestFrustumTool);
AutoDoRegisterFunctionsEnd