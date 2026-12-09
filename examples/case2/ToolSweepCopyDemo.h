#pragma once
#include "PBBimTools/IToolCopy.h"

// SweepDemo 的通用复制工具适配。
// 平台复制命令会把复制变换 transform 和复制数量 ncopy 传进来。
class ToolSweepCopyDemo : public IToolCopy
{
public:
	virtual void ElementsSelected(std::vector<BPEntityPtr>& refps) override;
	virtual void Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawEntitys) override;
	// 根据选中的实体生成新的 SweepDemo，并把它加入工程。
	virtual void Copy(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, unsigned int ncopy) override;
	virtual bool CacheDynamic() override { return true; }
};
