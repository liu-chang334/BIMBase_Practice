#include "stdafx.h"
#include "ToolSweepDeleteDemo.h"

void ToolSweepDeleteDemo::ElementsSelected(std::vector<BPEntityPtr>& refps)
{
}

TIErrorStatus ToolSweepDeleteDemo::Delete(std::vector<BPEntityPtr> const& refps)
{
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull())
			continue;

		BPProjectP pProject = ptrRef->getBPProject();
		if (pProject == nullptr)
			continue;

		// 通过实体找到其背后的 BPData，再用 DataKey 找到完整业务对象。
		BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid())
			continue;

		IBPObjectPtr ptrObjDelete = BPObjectExtensionManager::getInstance().getBPObject(*pProject, ptrData->getDataKey());
		if (ptrObjDelete.isNull())
			continue;

		// 转成 BPGraphicElement 后调用 deleteFromProject，平台会同步删除实体和业务数据。
		BPGraphicElementPtr ptrElementDelete = dynamic_cast<BPGraphicElement*>(ptrObjDelete.get());
		if (ptrElementDelete.isNull())
			continue;

		ptrElementDelete->deleteFromProject(*pProject);
	}

	return TIErrorStatus::succeed;
}

class SweepDeleteDemoFactory : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		// 平台执行删除命令时，通过工厂创建删除接口实例。
		ToolSweepDeleteDemo* p = new ToolSweepDeleteDemo();
		p->AddRef();
		return p;
	}
};

static SweepDeleteDemoFactory s_SweepDeleteDemoFactory;

AutoDoRegisterFunctionsBegin
// 把 SweepDemo 绑定到平台通用“删除”接口。
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameDelete, &s_SweepDeleteDemoFactory);
AutoDoRegisterFunctionsEnd
