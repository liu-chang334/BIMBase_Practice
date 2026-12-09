#pragma once
#include "SweepDemo.h"

/** @class
 *  @brief   扫掠体属性页
 *  @note:  属性面板只暴露作业要求中的路径控制点、截面半径、颜色和线宽；完整业务字段仍由 SweepDemo 写入 schema。
 */
class MySweepPropertyDemo : public IToolProperty
{
	enum SweepPropName
	{
		PathStartX,
		PathStartY,
		PathStartZ,
		PathMiddleX,
		PathMiddleY,
		PathMiddleZ,
		PathEndX,
		PathEndY,
		PathEndZ,
		SectionRadius,
		ColorRed,
		ColorGreen,
		ColorBlue,
		LineWeight,
		SweepPropCount
	};

public:
	MySweepPropertyDemo();
	~MySweepPropertyDemo();

	virtual void OnPropertyGet(std::vector<BPEntityP> const& refps, PBBimUIProperyList& lst) override;
	virtual TIErrorStatus OnPropertySet(std::vector<BPEntityP> const& refps, int index, PBBimUIPropertyItem const& item) override;

private:
	void __appendDoubleProperty(PBBimUIPropertyItem* properties, int propIndex, int objectIndex, double value, wchar_t const* name);
	void __appendIntProperty(PBBimUIPropertyItem* properties, int propIndex, int objectIndex, int value, wchar_t const* name);
	void __applyEntitySymbology(BPProjectR project, PModelIdCR modelId, DemoObject::SweepDemoP pSweep) const;
	int __clampColor(int value) const;
	int __clampLineWeight(int value) const;
};
