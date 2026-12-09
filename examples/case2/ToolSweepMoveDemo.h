#pragma once
#include "PBBimTools/IToolMove.h"

// SweepDemo 的通用移动工具适配。
// 当平台执行“移动”命令并选中 SweepDemo 时，会调用这个接口。
class ToolSweepMoveDemo : public IToolMove
{
public:
	ToolSweepMoveDemo();
	~ToolSweepMoveDemo();

	virtual void ElementsSelected(std::vector<BPEntityPtr>& refps) override;
	// 返回 true 表示平台可以缓存动态显示结果。
	virtual bool CacheDynamic() override { return true; }
	virtual void Dynamic(std::vector<BPEntityPtr> const& refps, GeTransformCR transform, BPRedrawEntitys& redrawElems) override;
	// 鼠标确认移动后，平台把最终 transform 传进来。
	virtual void Move(std::vector<BPEntityPtr> const& refps, GeTransformCR transform) override;
};
