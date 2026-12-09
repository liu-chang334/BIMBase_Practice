#pragma once
#include "PBBimTools/IToolCopy.h"

/** @class
 *  @brief   扫掠体通用复制工具
 */
class ToolSweepCopyDemo : public IToolCopy
{
public:
	virtual void ElementsSelected(std::vector<BPEntityPtr>& refps) override;
	virtual void Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawEntitys) override;
	virtual void Copy(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, unsigned int ncopy) override;
	virtual bool CacheDynamic() override { return true; }
};
