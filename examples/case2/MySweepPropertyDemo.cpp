#include "stdafx.h"
#include "MySweepPropertyDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

// 属性面板允许用户输入整数，这里统一限制颜色值范围。
static int ClampIntValue(int value, int minValue, int maxValue)
{
	return max(minValue, min(maxValue, value));
}

static IBPObjectPtr GetObjectFromEntity(BPEntityP entity)
{
	if (entity == nullptr)
		return IBPObjectPtr();

	// 从平台实体反查业务对象。这里返回的是带引用计数的智能指针，
	// 后续 dynamic_cast 得到的裸指针不能脱离 ptrObj 的生命周期单独保存。
	IBPObjectPtr ptrObj = BPObjectExtensionManager::getInstance().getBPObject(*entity);
	if (!ptrObj.isValid())
		return IBPObjectPtr();

	return ptrObj;
}

static SweepDemoP GetSweepFromObject(IBPObjectPtr const& ptrObj)
{
	if (!ptrObj.isValid())
		return nullptr;

	// 确认当前实体背后的业务对象确实是 SweepDemo，再允许属性面板读写。
	return dynamic_cast<SweepDemoP>(ptrObj.get());
}

static void AppendSweepProperties(SweepDemoCR sweep, PBBimUIProperyList& lst)
{
	lst.AppendGroup(L"SweepDemo");

	// Append 的顺序必须和 SweepPropName 枚举保持一致。
	int nIndex = 0;
	PBBimUIPropertyItem objectName(L"ObjectName", sweep.getObjectName().GetString());
	lst.Append(nIndex++, objectName);
	PBBimUIPropertyItem startPoint(L"StartPoint", sweep.getStartPoint());
	lst.Append(nIndex++, startPoint);
	PBBimUIPropertyItem middlePoint(L"MiddlePoint", sweep.getMiddlePoint());
	lst.Append(nIndex++, middlePoint);
	PBBimUIPropertyItem endPoint(L"EndPoint", sweep.getEndPoint());
	lst.Append(nIndex++, endPoint);
	PBBimUIPropertyItem length(L"Length", sweep.getLength());
	length.setReadOnly(true);
	length.setDescr(L"直线或圆弧路径的真实长度，由路径三点自动计算");
	lst.Append(nIndex++, length);
	PBBimUIPropertyItem sectionRadius(L"SectionRadius", sweep.getSectionRadius());
	lst.Append(nIndex++, sectionRadius);
	PBBimUIPropertyItem colorRed(L"ColorRed", sweep.getColorRed());
	lst.Append(nIndex++, colorRed);
	PBBimUIPropertyItem colorGreen(L"ColorGreen", sweep.getColorGreen());
	lst.Append(nIndex++, colorGreen);
	PBBimUIPropertyItem colorBlue(L"ColorBlue", sweep.getColorBlue());
	lst.Append(nIndex++, colorBlue);
	PBBimUIPropertyItem lineWeight(L"LineWeight", sweep.getLineWeight());
	lst.Append(nIndex++, lineWeight);
	PBBimUIPropertyItem showPath(L"ShowPath", sweep.getShowPath());
	lst.Append(nIndex++, showPath);
}

static void ApplySweepProperty(SweepDemoR sweep, int index, PBBimUIPropertyItem const& item)
{
	switch (index)
	{
	case MySweepPropertyDemo::SweepPropName::ObjectName:
	{
		std::wstring value;
		item.getValue(value);
		sweep.setObjectName(value.c_str());
	}
	break;
	case MySweepPropertyDemo::SweepPropName::StartPoint:
	{
		GePoint3d value = sweep.getStartPoint();
		item.getValue(value);
		GePoint3d ptMiddle = sweep.getMiddlePoint();
		if (sweep.isArcPath())
			sweep.setPathByThreePoints(value, ptMiddle, sweep.getEndPoint());
		else
			sweep.setPathByPoints(value, sweep.getEndPoint());
	}
	break;
	case MySweepPropertyDemo::SweepPropName::MiddlePoint:
	{
		GePoint3d value = sweep.getMiddlePoint();
		item.getValue(value);
		sweep.setMiddlePoint(value);
	}
	break;
	case MySweepPropertyDemo::SweepPropName::EndPoint:
	{
		GePoint3d value = sweep.getEndPoint();
		item.getValue(value);
		GePoint3d ptMiddle = sweep.getMiddlePoint();
		if (sweep.isArcPath())
			sweep.setPathByThreePoints(sweep.getStartPoint(), ptMiddle, value);
		else
			sweep.setPathByPoints(sweep.getStartPoint(), value);
	}
	break;
	case MySweepPropertyDemo::SweepPropName::SectionRadius:
	{
		double value = 0;
		item.getValue(value);
		sweep.setSectionRadius(max(1.0, value));
	}
	break;
	case MySweepPropertyDemo::SweepPropName::ColorRed:
	{
		int value = 0;
		item.getValue(value);
		sweep.setColorRed(ClampIntValue(value, 0, 255));
	}
	break;
	case MySweepPropertyDemo::SweepPropName::ColorGreen:
	{
		int value = 0;
		item.getValue(value);
		sweep.setColorGreen(ClampIntValue(value, 0, 255));
	}
	break;
	case MySweepPropertyDemo::SweepPropName::ColorBlue:
	{
		int value = 0;
		item.getValue(value);
		sweep.setColorBlue(ClampIntValue(value, 0, 255));
	}
	break;
	case MySweepPropertyDemo::SweepPropName::LineWeight:
	{
		int value = 0;
		item.getValue(value);
		sweep.setLineWeight(max(0, value));
	}
	break;
	case MySweepPropertyDemo::SweepPropName::ShowPath:
	{
		bool value = false;
		item.getValue(value);
		sweep.setShowPath(value);
	}
	break;
	default:
		break;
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
	IBPObjectPtr ptrSweepObj;
	SweepDemoP pSweep = nullptr;
	for (auto elementRef : refps)
	{
		// 平台可能一次传入多个选中实体，这里找到第一个有效 SweepDemo 用于显示属性。
		ptrSweepObj = GetObjectFromEntity(elementRef);
		pSweep = GetSweepFromObject(ptrSweepObj);
		if (pSweep != nullptr)
			break;
	}

	if (pSweep == nullptr)
		return;

	AppendSweepProperties(*pSweep, lst);
}

TIErrorStatus MySweepPropertyDemo::OnPropertySet(std::vector<BPEntityP> const& refps, int index, PBBimUIPropertyItem const& item)
{
	for (auto elementRef : refps)
	{
		if (elementRef == nullptr)
			continue;

		BPProjectP pProject = elementRef->getBPProject();
		if (pProject == nullptr)
			continue;

		// 先从实体拿到业务对象，再根据属性 index 修改对应字段。
		IBPObjectPtr ptrSweepObj = GetObjectFromEntity(elementRef);
		SweepDemoP pSweep = GetSweepFromObject(ptrSweepObj);
		if (pSweep == nullptr)
			continue;

		ApplySweepProperty(*pSweep, index, item);

		// 修改完成后必须 replaceInProject，平台才会重新写数据并刷新几何。
		pSweep->replaceInProject(*pProject);
	}

	return TIErrorStatus::succeed;
}

void MySweepPropertyDemo::OnDataPropertyGet(std::vector<BPDataPtr> const& refps, PBBimUIProperyList& lst)
{
	for (BPDataPtr const& ptrData : refps)
	{
		if (!ptrData.isValid())
			continue;

		IBPObjectPtr ptrSweepObj = BPObjectExtensionManager::getInstance().getBPObject(*ptrData);
		SweepDemoP pSweep = GetSweepFromObject(ptrSweepObj);
		if (pSweep != nullptr)
		{
			AppendSweepProperties(*pSweep, lst);
			return;
		}
	}
}

TIErrorStatus MySweepPropertyDemo::OnDataPropertySet(std::vector<BPDataPtr> const& refps, int index, PBBimUIPropertyItem const& item)
{
	for (BPDataPtr const& ptrData : refps)
	{
		if (!ptrData.isValid())
			continue;

		BPProjectP pProject = ptrData->getProject();
		if (pProject == nullptr)
			continue;

		IBPObjectPtr ptrSweepObj = BPObjectExtensionManager::getInstance().getBPObject(*ptrData);
		SweepDemoP pSweep = GetSweepFromObject(ptrSweepObj);
		if (pSweep == nullptr)
			continue;

		ApplySweepProperty(*pSweep, index, item);
		pSweep->replaceInProject(*pProject);
	}

	return TIErrorStatus::succeed;
}

class SweepPropertyFactoryDemo : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		// 平台需要属性面板接口时会调用工厂创建实例。
		MySweepPropertyDemo* p = new MySweepPropertyDemo();
		p->AddRef();
		return p;
	}
};

static SweepPropertyFactoryDemo s_SweepPropertyFactory;

AutoDoRegisterFunctionsBegin
// 将 SweepDemo 这个 class 绑定到属性面板接口。
// 选中 SweepDemo 时，平台就能找到 MySweepPropertyDemo 来显示和修改属性。
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameProperty, &s_SweepPropertyFactory);
AutoDoRegisterFunctionsEnd
