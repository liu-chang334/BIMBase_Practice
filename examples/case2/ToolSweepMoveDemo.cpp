#include "stdafx.h"
#include "ToolSweepMoveDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

ToolSweepMoveDemo::ToolSweepMoveDemo()
{
}

ToolSweepMoveDemo::~ToolSweepMoveDemo()
{
}

void ToolSweepMoveDemo::ElementsSelected(std::vector<BPEntityPtr>& refps)
{
}

void ToolSweepMoveDemo::Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawElems)
{
}

void ToolSweepMoveDemo::Move(std::vector<BPEntityPtr> const& refps, GeTransformCR transform)
{
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull())
			continue;

		// 通用移动不需要完整查询业务对象扩展。
		// 直接从实体拿 BPData，再 initFromData 成 SweepDemo 临时对象即可。
		BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid())
			continue;

		SweepDemo sweep;
		sweep.initFromData(*ptrData);
		// onTransform 作用在对象 placement 上，等价于整体移动/旋转对象。
		sweep.onTransform(transform);
		// replaceInProject 会重新写 schema 数据并刷新实体图形。
		sweep.replaceInProject(*ptrRef->getBPProject());
	}
}

class SweepMoveDemoFactory : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		// 平台执行移动命令时，通过工厂创建移动接口实例。
		ToolSweepMoveDemo* p = new ToolSweepMoveDemo();
		p->AddRef();
		return p;
	}
};

static SweepMoveDemoFactory s_SweepMoveDemoFactory;

AutoDoRegisterFunctionsBegin
// 把 SweepDemo 绑定到平台通用“移动”接口。
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameMove, &s_SweepMoveDemoFactory);
AutoDoRegisterFunctionsEnd
