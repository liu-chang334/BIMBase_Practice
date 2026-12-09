#pragma once
#include "PBBimTools/IToolDelete.h"

/** @class
 *  @brief   扫掠体通用删除工具
 */
class ToolSweepDeleteDemo : public IToolDelete
{
public:
	virtual void ElementsSelected(std::vector<BPEntityPtr>& refps) override;
	virtual TIErrorStatus Delete(std::vector<BPEntityPtr> const& refps) override;
};
