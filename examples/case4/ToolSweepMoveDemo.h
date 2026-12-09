#pragma once
#include "PBBimTools/IToolMove.h"

/** @class
 *  @brief   扫掠体通用移动工具
 */
class ToolSweepMoveDemo : public IToolMove
{
public:
	ToolSweepMoveDemo();
	~ToolSweepMoveDemo();
	virtual void ElementsSelected(std::vector<BPEntityPtr>& refps) override;
	virtual bool CacheDynamic() override { return true; }
	virtual void Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawElems) override;
	virtual void Move(std::vector<BPEntityPtr> const& refps, GeTransformCR transform) override;
};
