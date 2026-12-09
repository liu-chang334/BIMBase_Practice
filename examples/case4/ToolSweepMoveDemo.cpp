#include "stdafx.h"
#include "ToolSweepMoveDemo.h"
#include "SweepDemo.h"

using namespace DemoObject;

namespace
{
	bool getEntitySymbology(BPEntityCR entity, BPSymbology& symbology)
	{
		BPGraphicsPtr ptrGraphics = BPGraphics::getGraphicsFromEntity(entity);
		if (ptrGraphics.isNull())
			return false;
		symbology = ptrGraphics->getSymbology();
		return true;
	}

	void applySweepSymbology(DemoObject::SweepDemoCR sweep, BPProjectR project, PModelIdCR modelId, BPSymbology const* oldSymbology)
	{
		BPDataKey key = sweep.getDataKey();
		BPEntityId entityId = BPEntityUtil::getPrimaryEntityWithData(project, key, modelId);
		BPEntity entity(entityId, project);
		BPGraphicsPtr ptrGraphics = BPGraphics::getGraphicsFromEntity(entity);
		if (ptrGraphics.isNull())
			return;
		BPSymbology symbology = oldSymbology != nullptr ? *oldSymbology : ptrGraphics->getSymbology();
		if (oldSymbology == nullptr)
		{
			// 没有原图元样式时才使用业务字段中的颜色；复制/移动时优先保留对象当前显示颜色。
			BPColorDef colorDef(sweep.getColorRed(), sweep.getColorGreen(), sweep.getColorBlue());
			symbology.color = BPColorUtil::getEntityColor(colorDef, project, true);
		}
		int lineWeight = (int)sweep.getLineWeight();
		if (lineWeight < 0) lineWeight = 0;
		if (lineWeight > 64) lineWeight = 64;
		symbology.weight = (UInt32)lineWeight;
		ptrGraphics->setSymbologySource(BPSymbologySource::enEntity);
		ptrGraphics->setSymbology(symbology);
		ptrGraphics->updateEntityWithGraphics(&entity);
	}

	void transformSweepPath(DemoObject::SweepDemoR sweep, GeTransformCR transform)
	{
		std::vector<GePoint3d> pathPoints = sweep.getPathPointArray();
		for (size_t i = 0; i < pathPoints.size(); ++i)
		{
			pathPoints[i] = GePoint3d::createByTransform(transform, pathPoints[i]);
		}
		// SweepDemo 的路径点按世界坐标持久化，通用编辑时直接更新 起点/中点/终点字段，避免 placement 与夹点数据不同步。
		sweep.setPathPointArray(pathPoints);
	}
}

ToolSweepMoveDemo::ToolSweepMoveDemo() {}
ToolSweepMoveDemo::~ToolSweepMoveDemo() {}
void ToolSweepMoveDemo::Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawElems) {}
void ToolSweepMoveDemo::ElementsSelected(std::vector<BPEntityPtr>& refps) {}

void ToolSweepMoveDemo::Move(std::vector<BPEntityPtr> const& refps, GeTransformCR transform)
{
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull()) continue;
		BPProjectP pProject = ptrRef->getBPProject();
		if (pProject == nullptr) continue;
		BPModelBaseP pModel = pProject->getActiveModel();
		if (pModel == nullptr) continue;
		BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid()) continue;
		SweepDemo sweep;
		if (SUCCESS != sweep.initFromData(*ptrData)) continue;
		BPSymbology oldSymbology;
		bool hasOldSymbology = getEntitySymbology(*ptrRef, oldSymbology);
		// 路径点是 SweepDemo 的核心业务数据，移动时直接变换起点/中点/终点，保证结构树/夹点/图形一致。
		transformSweepPath(sweep, transform);
		if (SUCCESS != sweep.replaceInProject(*pProject)) continue;
		applySweepSymbology(sweep, *pProject, pModel->getModelId(), hasOldSymbology ? &oldSymbology : nullptr);
	}
}

class SweepMoveDemoFactory : public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		ToolSweepMoveDemo* p = new ToolSweepMoveDemo();
		p->AddRef();
		return p;
	}
};
static SweepMoveDemoFactory s_SweepMoveDemoFactory;

AutoDoRegisterFunctionsBegin
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_SWEEP_Demo, IToolNameMove, &s_SweepMoveDemoFactory);
AutoDoRegisterFunctionsEnd
