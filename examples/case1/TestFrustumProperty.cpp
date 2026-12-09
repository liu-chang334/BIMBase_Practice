#include "stdafx.h"
#include "TestFrustum.h"
#include "TestFrustumProperty.h"

using namespace DemoObject;

void TestFrustumProperty::OnPropertyGet(std::vector<BPEntityP> const& refps, PBBimUIProperyList& lst)
{
	//选择集中的对象的个数
	if (refps.size() == 0)
		return;
	BPEntityId eleId;
	std::vector<IBPObjectPtr> pbObjs;
	BPProjectP pProject = nullptr;

	for (auto elementRef : refps)
	{
		if (NULL == pProject)
		{
			pProject = elementRef->getBPProject();
			if (pProject == NULL)
				continue;
		}
		IBPObjectPtr ptrPbObj = BPObjectExtensionManager::getInstance().getBPObject(*elementRef);
		if (!ptrPbObj.isValid())
			continue;
		pbObjs.push_back(ptrPbObj);
	}


	if (pbObjs.size() < 1)
		return;
	PBBimUIPropertyItem properties[FrustumPropName::CubePropCount];
	for (int i = 0; i < pbObjs.size(); ++i)
	{
		IBPObjectPtr ptrObject = pbObjs.at(i);
		TestFrustumP pTestFrustum = dynamic_cast<TestFrustumP>(ptrObject.get());
		if (NULL == pTestFrustum)
			continue;

		// ----------------------------------------底面长度---------------------------------------
		{
			double nBottomLength = pTestFrustum->getBottomLength();
			if (0 == i)
			{
				PBBimUIPropertyItem item(L"底面长度", nBottomLength);
				properties[FrustumPropName::BottomLength].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::BottomLength];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					double oldLength;
					oldItem->getValue(oldLength);
					if (oldLength != nBottomLength)
						properties[FrustumPropName::BottomLength].setMultiValue(true);
				}
			}
		}

		// ----------------------------------------底面宽度---------------------------------------
		{
			double nBottomWidth = pTestFrustum->getBottomWidth();
			if (0 == i)
			{
				PBBimUIPropertyItem item(L"底面宽度", nBottomWidth);
				properties[FrustumPropName::BottomWidth].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::BottomWidth];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					double nOldWidth;
					oldItem->getValue(nOldWidth);
					if (nOldWidth != nBottomWidth)
						properties[FrustumPropName::BottomWidth].setMultiValue(true);
				}
			}
		}

		// ----------------------------------------高度---------------------------------------
		{
			double nHeight = pTestFrustum->getHeight();
			if (0 == i)
			{
				PBBimUIPropertyItem item(L"高度", nHeight);
				properties[FrustumPropName::Height].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::Height];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					double nNoldHeight;
					oldItem->getValue(nNoldHeight);
					if (nNoldHeight != nHeight)
						properties[FrustumPropName::Height].setMultiValue(true);
				}
			}
		}
		

		// ----------------------------------------颜色R---------------------------------------
		{
			int nColorR = pTestFrustum->getColorR();
			if (0 == i)
			{
				PBBimUIPropertyItem item(L"颜色R", nColorR);
				properties[FrustumPropName::ColorR].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::ColorR];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					int nNoldHeight;
					oldItem->getValue(nNoldHeight);
					if (nNoldHeight != nColorR)
						properties[FrustumPropName::ColorR].setMultiValue(true);
				}
			}
		}

		// ----------------------------------------颜色G---------------------------------------
		{
			int nColorG = pTestFrustum->getColorG();
			if (0 == i)
			{
				PBBimUIPropertyItem item(L"颜色G", nColorG);
				properties[FrustumPropName::ColorG].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::ColorG];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					int nNoldHeight;
					oldItem->getValue(nNoldHeight);
					if (nNoldHeight != nColorG)
						properties[FrustumPropName::ColorR].setMultiValue(true);
				}
			}
		}

		// ----------------------------------------颜色B---------------------------------------
		{
			int nColorB = pTestFrustum->getColorB();
			if (0 == i)
			{
				PBBimUIPropertyItem item(L"颜色R", nColorB);
				properties[FrustumPropName::ColorB].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::ColorB];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					int nNoldHeight;
					oldItem->getValue(nNoldHeight);
					if (nNoldHeight != nColorB)
						properties[FrustumPropName::ColorR].setMultiValue(true);
				}
			}
		}
		
		// ----------------------------------------扩展属性---------------------------------------
		{
			BPExtendPropertySet extendPropertySet = pTestFrustum->getExtendPropertySet();
			BPPropertyValue propertyValue;
			CString sExtendValue = _T("");
			if (extendPropertySet.getSubParam(_T("扩展属性"), propertyValue))
			{
				if (propertyValue.m_type = BPPropertyValue::String)
				{
					sExtendValue = propertyValue.m_value.m_valueString.c_str();
				}
			}
			else if (extendPropertySet.getSubParam(_T("自定义属性"), propertyValue))
			{
				if (propertyValue.m_type = BPPropertyValue::String)
				{
					sExtendValue = propertyValue.m_value.m_valueString.c_str();
				}
			}

			if (0 == i)
			{
				PBBimUIPropertyItem item(L"扩展属性", sExtendValue);
				properties[FrustumPropName::ExtendProperty].swap(item);
			}
			else
			{
				PBBimUIPropertyItem* oldItem = &properties[FrustumPropName::ExtendProperty];
				if (!oldItem->multiValue())     // 比较判断是否为多值
				{
					PBBimUIPropertyItem::ListValue oldType;
					std::wstring oldExtendValue;
					oldItem->getValue(oldExtendValue);
					if (oldExtendValue != sExtendValue.GetString())
						properties[FrustumPropName::ExtendProperty].setMultiValue(true);
				}
			}
		}

	}

	lst.AppendGroup(L"构件属性");
	int nIndex = 0;

	for (int i = 0; i < FrustumPropName::CubePropCount; ++i)
	{
		lst.Append(nIndex++, properties[i]);
	}

}

TIErrorStatus TestFrustumProperty::OnPropertySet(std::vector<BPEntityP> const& refps, int index, PBBimUIPropertyItem const& item)
{
	BPProjectP pProject = NULL;
	std::vector<IBPObjectPtr> pbObjs;
	for (auto elementRef : refps)
	{
		if (NULL == pProject)
		{
			pProject = elementRef->getBPProject();
			if (pProject == NULL)
				continue;
		}
		IBPObjectPtr ptrPbObj = BPObjectExtensionManager::getInstance().getBPObject(*elementRef);
		if (!ptrPbObj.isValid())
			continue;
		pbObjs.push_back(ptrPbObj);
	}

	if (pbObjs.size() < 1)
		return TIErrorStatus::failed;

	for (int indexGj = 0; indexGj < pbObjs.size(); ++indexGj)
	{
		IBPObjectPtr ptrObject = pbObjs.at(indexGj);
		TestFrustumP pTestFrustum = dynamic_cast<TestFrustumP>(ptrObject.get());
		if (pTestFrustum == nullptr)
			continue;

		switch (index)
		{
		case FrustumPropName::BottomLength:
		{
			double nLen = 0;
			item.getValue(nLen);
			pTestFrustum->setBottomLength(nLen);
		}
		break;
		case FrustumPropName::Height:
		{
			double  nHeight = 0;
			item.getValue(nHeight);
			pTestFrustum->setHeight(nHeight);
		}
		break;
		case FrustumPropName::BottomWidth:
		{
			double  nWidth = 0.0;
			item.getValue(nWidth);
			pTestFrustum->setBottomWidth(nWidth);
		}
		break;
		case FrustumPropName::ColorR:
		{
			int ColorR = 0.0;
			item.getValue(ColorR);
			pTestFrustum->setColorR(ColorR);
		}
		break;
		case FrustumPropName::ColorG:
		{
			int ColorG = 0.0;
			item.getValue(ColorG);
			pTestFrustum->setColorG(ColorG);
		}
		break;
		case FrustumPropName::ColorB:
		{
			int ColorB = 0.0;
			item.getValue(ColorB);
			pTestFrustum->setColorB(ColorB);
		}
		break;
		default:
			break;

		}
		pTestFrustum->replaceInProject(*pProject);

	}
	return TIErrorStatus::succeed;
}


class TestFrustumPropertyFactory :public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		TestFrustumProperty* p = new TestFrustumProperty();
		p->AddRef();
		return p;
	}
};

static TestFrustumPropertyFactory s_TestFrustumPropertyFactory;

AutoDoRegisterFunctionsBegin
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_TEST_FRUSTUM, IToolNameProperty, &s_TestFrustumPropertyFactory);
AutoDoRegisterFunctionsEnd
