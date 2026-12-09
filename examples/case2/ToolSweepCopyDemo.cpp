#include "stdafx.h"
#include "ToolSweepCopyDemo.h"

void ToolSweepCopyDemo::ElementsSelected(std::vector<BPEntityPtr>& refps)
{
}

void ToolSweepCopyDemo::Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawEntitys)
{
}

void ToolSweepCopyDemo::Copy(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, unsigned int ncopy)
{
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull())
			continue;

		BPProjectP pProject = ptrRef->getBPProject();
		if (pProject == nullptr || pProject->getActiveModel() == nullptr)
			continue;

		// 先从实体上拿到 BPData，BPDataKey 是业务对象在工程数据中的身份标识。
		BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid())
			continue;

		// 用 DataKey 从工程中还原完整业务对象。
		// 复制场景要保留对象类型和全部属性，所以这里比 initFromData 更适合。
		IBPObjectPtr ptrObjCopy = BPObjectExtensionManager::getInstance().getBPObject(*pProject, ptrData->getDataKey());
		if (ptrObjCopy.isNull())
			continue;

		// SweepDemo 继承自 BPGraphicElement，转成基类后即可使用通用的 transform/addToProject。
		BPGraphicElementPtr ptrElementCopy = dynamic_cast<BPGraphicElement*>(ptrObjCopy.get());
		if (ptrElementCopy.isNull())
			continue;

		// transform 是平台复制命令传入的位移/旋转矩阵。
		ptrElementCopy->onTransform(transform);
		ptrElementCopy->addToProject(*pProject, pProject->getActiveModel()->getModelId());
	}
}

class SweepCopyDemoFactory : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		// 平台执行复制命令时，通过工厂创建复制接口实例。
		ToolSweepCopyDemo* p = new ToolSweepCopyDemo();
		p->AddRef();
		return p;
	}
};

static SweepCopyDemoFactory s_SweepCopyDemoFactory;

AutoDoRegisterFunctionsBegin
// 把 SweepDemo 绑定到平台通用“复制”接口。
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameCopy, &s_SweepCopyDemoFactory);
AutoDoRegisterFunctionsEnd
