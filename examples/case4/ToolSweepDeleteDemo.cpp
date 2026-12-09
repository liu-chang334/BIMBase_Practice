#include "stdafx.h"
#include "ToolSweepDeleteDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

void ToolSweepDeleteDemo::ElementsSelected(std::vector<BPEntityPtr>& refps) {}

TIErrorStatus ToolSweepDeleteDemo::Delete(std::vector<BPEntityPtr> const& refps)
{
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull()) continue;
		BPProjectP pProject = ptrRef->getBPProject();
		if (pProject == nullptr) continue;
		BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid()) continue;
		SweepDemo sweep;
		if (SUCCESS != sweep.initFromData(*ptrData)) continue;
		sweep.deleteFromProject(*pProject);
	}
	return TIErrorStatus::succeed;
}

class SweepDeleteDemoFactory : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		ToolSweepDeleteDemo* p = new ToolSweepDeleteDemo();
		p->AddRef();
		return p;
	}
};
static SweepDeleteDemoFactory s_SweepDeleteDemoFactory;

AutoDoRegisterFunctionsBegin
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameDelete, &s_SweepDeleteDemoFactory);
AutoDoRegisterFunctionsEnd
