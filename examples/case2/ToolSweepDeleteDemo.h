#pragma once
#include "PBBimTools/IToolDelete.h"

// SweepDemo 的通用删除工具适配。
// 平台删除命令会调用 Delete，将选中对象从工程中移除。
class ToolSweepDeleteDemo : public IToolDelete
{
public:
	virtual void ElementsSelected(std::vector<BPEntityPtr>& refps) override;
	// 返回 TIErrorStatus::succeed 表示删除流程已处理完成。
	virtual TIErrorStatus Delete(std::vector<BPEntityPtr> const& refps) override;
};
