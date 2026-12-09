#pragma once
/** @class
 *  @brief   SweepDemo ¸´ÖÆ¹¤¾ß
 *  @author  wengjiangtao
 */

class ToolSweepCopyDemo : public IToolCopy
{
public:
	virtual void ElementsSelected(
		std::vector<::BIMBase::Core::BPEntityPtr>& refps) override;

	virtual void Dynamic(
		std::vector<::BIMBase::Core::BPEntityPtr> const& refps,
		p3d::GeTransformCR transform,
		::BIMBase::Core::BPRedrawEntitys& redrawEntitys) override;

	virtual void Copy(
		std::vector<::BIMBase::Core::BPEntityPtr> const& refps,
		p3d::GeTransformCR transform,
		unsigned int ncopy) override;

	virtual bool CacheDynamic() override { return true; };
};