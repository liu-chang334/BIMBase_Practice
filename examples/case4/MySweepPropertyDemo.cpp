#include "stdafx.h"
#include "MySweepPropertyDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

namespace
{
	void setPointCoord(GePoint3dR point, int coordIndex, double value)
	{
		if (coordIndex == 0)
			point.x = value;
		else if (coordIndex == 1)
			point.y = value;
		else
			point.z = value;
	}

	void setPathCoord(SweepDemoR sweep, int propIndex, double value)
	{
		GePoint3d point = GePoint3d::createByZero();
		int role = propIndex / 3;
		int coordIndex = propIndex % 3;
		if (role == 0)
		{
			point = sweep.getPathStartPoint();
			setPointCoord(point, coordIndex, value);
			sweep.setPathStartPoint(point);
		}
		else if (role == 1)
		{
			point = sweep.getPathMiddlePoint();
			setPointCoord(point, coordIndex, value);
			sweep.setPathMiddlePoint(point);
		}
		else
		{
			point = sweep.getPathEndPoint();
			setPointCoord(point, coordIndex, value);
			sweep.setPathEndPoint(point);
		}
	}
}

MySweepPropertyDemo::MySweepPropertyDemo()
{
}

MySweepPropertyDemo::~MySweepPropertyDemo()
{
}

void MySweepPropertyDemo::OnPropertyGet(std::vector<BPEntityP> const& refps, PBBimUIProperyList& lst)
{
	std::vector<IBPObjectPtr> pbObjs;
	for (auto elementRef : refps)
	{
		IBPObjectPtr ptrObj = BPObjectExtensionManager::getInstance().getBPObject(*elementRef);
		if (!ptrObj.isValid())
			continue;
		if (dynamic_cast<SweepDemoP>(ptrObj.get()) == nullptr)
			continue;
		pbObjs.push_back(ptrObj);
	}
	if (pbObjs.empty())
		return;

	PBBimUIPropertyItem properties[SweepPropName::SweepPropCount];
	for (int i = 0; i < (int)pbObjs.size(); ++i)
	{
		SweepDemoP pSweep = dynamic_cast<SweepDemoP>(pbObjs.at(i).get());
		if (pSweep == nullptr)
			continue;

		GePoint3d startPt = pSweep->getPathStartPoint();
		GePoint3d middlePt = pSweep->getPathMiddlePoint();
		GePoint3d endPt = pSweep->getPathEndPoint();

		__appendDoubleProperty(properties, PathStartX, i, startPt.x, L"路径起点X");
		__appendDoubleProperty(properties, PathStartY, i, startPt.y, L"路径起点Y");
		__appendDoubleProperty(properties, PathStartZ, i, startPt.z, L"路径起点Z");
		__appendDoubleProperty(properties, PathMiddleX, i, middlePt.x, L"路径中点X");
		__appendDoubleProperty(properties, PathMiddleY, i, middlePt.y, L"路径中点Y");
		__appendDoubleProperty(properties, PathMiddleZ, i, middlePt.z, L"路径中点Z");
		__appendDoubleProperty(properties, PathEndX, i, endPt.x, L"路径终点X");
		__appendDoubleProperty(properties, PathEndY, i, endPt.y, L"路径终点Y");
		__appendDoubleProperty(properties, PathEndZ, i, endPt.z, L"路径终点Z");
		__appendDoubleProperty(properties, SectionRadius, i, pSweep->getSectionRadius(), L"截面半径");
		__appendIntProperty(properties, ColorRed, i, pSweep->getColorRed(), L"颜色R");
		__appendIntProperty(properties, ColorGreen, i, pSweep->getColorGreen(), L"颜色G");
		__appendIntProperty(properties, ColorBlue, i, pSweep->getColorBlue(), L"颜色B");
		__appendIntProperty(properties, LineWeight, i, __clampLineWeight((int)pSweep->getLineWeight()), L"线宽");
	}

	lst.AppendGroup(L"扫掠体属性");
	int nIndex = 0;
	for (int i = 0; i < SweepPropName::SweepPropCount; ++i)
		lst.Append(nIndex++, properties[i]);
}

TIErrorStatus MySweepPropertyDemo::OnPropertySet(std::vector<BPEntityP> const& refps, int index, PBBimUIPropertyItem const& item)
{
	BPProjectP pProject = nullptr;
	std::vector<IBPObjectPtr> pbObjs;
	for (auto elementRef : refps)
	{
		if (pProject == nullptr)
			pProject = elementRef->getBPProject();
		IBPObjectPtr ptrObj = BPObjectExtensionManager::getInstance().getBPObject(*elementRef);
		if (!ptrObj.isValid())
			continue;
		if (dynamic_cast<SweepDemoP>(ptrObj.get()) == nullptr)
			continue;
		pbObjs.push_back(ptrObj);
	}
	if (pbObjs.empty() || pProject == nullptr)
		return TIErrorStatus::failed;
	BPModelBaseP pModel = pProject->getActiveModel();
	if (pModel == nullptr)
		return TIErrorStatus::failed;
	PModelId modelId = pModel->getModelId();

	for (int i = 0; i < (int)pbObjs.size(); ++i)
	{
		SweepDemoP pSweep = dynamic_cast<SweepDemoP>(pbObjs.at(i).get());
		if (pSweep == nullptr)
			continue;

		if (index >= PathStartX && index <= PathEndZ)
		{
			double value = 0;
			item.getValue(value);
			setPathCoord(*pSweep, index, value);
		}
		else if (index == SectionRadius)
		{
			double value = 0;
			item.getValue(value);
			pSweep->setSectionRadius(value);
		}
		else if (index == ColorRed)
		{
			int value = 0;
			item.getValue(value);
			pSweep->setColorRed(__clampColor(value));
		}
		else if (index == ColorGreen)
		{
			int value = 0;
			item.getValue(value);
			pSweep->setColorGreen(__clampColor(value));
		}
		else if (index == ColorBlue)
		{
			int value = 0;
			item.getValue(value);
			pSweep->setColorBlue(__clampColor(value));
		}
		else if (index == LineWeight)
		{
			int value = 0;
			item.getValue(value);
			pSweep->setLineWeight(__clampLineWeight(value));
		}

		// 属性修改后重建业务对象，再按业务字段恢复颜色和线宽，避免 replaceInProject 丢失显示样式。
		if (SUCCESS != pSweep->replaceInProject(*pProject))
			continue;
		__applyEntitySymbology(*pProject, modelId, pSweep);
	}
	return TIErrorStatus::succeed;
}

void MySweepPropertyDemo::__appendDoubleProperty(PBBimUIPropertyItem* properties, int propIndex, int objectIndex, double value, wchar_t const* name)
{
	if (objectIndex == 0)
	{
		PBBimUIPropertyItem item(name, value);
		properties[propIndex].swap(item);
		return;
	}
	double oldValue = 0.0;
	properties[propIndex].getValue(oldValue);
	if (oldValue != value)
		properties[propIndex].setMultiValue(true);
}

void MySweepPropertyDemo::__appendIntProperty(PBBimUIPropertyItem* properties, int propIndex, int objectIndex, int value, wchar_t const* name)
{
	if (objectIndex == 0)
	{
		PBBimUIPropertyItem item(name, value);
		properties[propIndex].swap(item);
		return;
	}
	int oldValue = 0;
	properties[propIndex].getValue(oldValue);
	if (oldValue != value)
		properties[propIndex].setMultiValue(true);
}

void MySweepPropertyDemo::__applyEntitySymbology(BPProjectR project, PModelIdCR modelId, SweepDemoP pSweep) const
{
	if (pSweep == nullptr)
		return;
	BPDataKey key = pSweep->getDataKey();
	BPEntityId entityId = BPEntityUtil::getPrimaryEntityWithData(project, key, modelId);
	BPEntity entity(entityId, project);
	BPGraphicsPtr ptrGraphic = BPGraphics::getGraphicsFromEntity(entity);
	if (ptrGraphic.isNull())
		return;
	BPColorDef colorDef(pSweep->getColorRed(), pSweep->getColorGreen(), pSweep->getColorBlue());
	BPSymbology sys = ptrGraphic->getSymbology();
	sys.color = BPColorUtil::getEntityColor(colorDef, project, true);
	sys.weight = (UInt32)__clampLineWeight((int)pSweep->getLineWeight());
	ptrGraphic->setSymbologySource(BPSymbologySource::enEntity);
	ptrGraphic->setSymbology(sys);
	ptrGraphic->updateEntityWithGraphics(&entity);
}

int MySweepPropertyDemo::__clampColor(int value) const
{
	if (value < 0) return 0;
	if (value > 255) return 255;
	return value;
}

int MySweepPropertyDemo::__clampLineWeight(int value) const
{
	if (value < 0) return 0;
	if (value > 64) return 64;
	return value;
}

class SweepPropertyFactoryDemo : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		MySweepPropertyDemo* p = new MySweepPropertyDemo();
		p->AddRef();
		return p;
	}
};

static SweepPropertyFactoryDemo s_SweepPropertyFactory;

AutoDoRegisterFunctionsBegin
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameProperty, &s_SweepPropertyFactory);
AutoDoRegisterFunctionsEnd
