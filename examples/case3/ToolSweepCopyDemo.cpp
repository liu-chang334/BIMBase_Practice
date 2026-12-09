#include "stdafx.h"
#include "ToolSweepCopyDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

void ToolSweepCopyDemo::ElementsSelected(
	std::vector<::BIMBase::Core::BPEntityPtr>& refps)
{
}

void ToolSweepCopyDemo::Dynamic(
	std::vector<::BIMBase::Core::BPEntityPtr> const& refps,
	p3d::GeTransformCR transform,
	::BIMBase::Core::BPRedrawEntitys& redrawEntitys)
{
}

void ToolSweepCopyDemo::Copy(
	std::vector<::BIMBase::Core::BPEntityPtr> const& refps,
	p3d::GeTransformCR transform,
	unsigned int ncopy)
{
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull())
			continue;

		BPProjectP pProject = ptrRef->getBPProject();
		if (pProject == nullptr)
			continue;

		BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid())
			continue;

		SweepDemoPtr ptrSweepCopy = SweepDemo::create(*ptrData);
		if (ptrSweepCopy == nullptr)
			continue;

		ptrSweepCopy->onTransform(transform);

		ptrSweepCopy->addToProject(
			*pProject,
			pProject->getActiveModel()->getModelId());
	}
}

// ×¢²á¸´ÖÆ¹¤¾ß
class SweepCopyDemoFactory : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		ToolSweepCopyDemo* p = new ToolSweepCopyDemo();
		p->AddRef();
		return p;
	}
};

static SweepCopyDemoFactory s_SweepCopyDemoFactory;

AutoDoRegisterFunctionsBegin
PBBimToolsInterfaceManager::RegisterFactory("SweepDemo", IToolNameCopy, &s_SweepCopyDemoFactory);
AutoDoRegisterFunctionsEnd;

