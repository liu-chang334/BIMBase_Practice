#pragma once
#include "PBBimTools/IToolProperty.h"

// 扫掠体属性面板适配类。
// 平台选中 SweepDemo 后，会通过注册表找到这个类来读取和修改属性。
class MySweepPropertyDemo : public IToolProperty
{
public:
	// 枚举顺序必须和 OnPropertyGet 中 Append 的顺序一致。
	// OnPropertySet 收到的 index 就是这里的枚举值。
	enum SweepPropName
	{
		ObjectName,
		StartPoint,
		MiddlePoint,
		EndPoint,
		Length,
		SectionRadius,
		ColorRed,
		ColorGreen,
		ColorBlue,
		LineWeight,
		ShowPath,
		SweepPropCount
	};

	MySweepPropertyDemo();
	~MySweepPropertyDemo();

	// 把 C++ 对象属性展示到 BIMBase 属性面板。
	virtual void OnPropertyGet(std::vector<BPEntityP> const& refps, PBBimUIProperyList& lst) override;
	// 用户在属性面板中修改某项时，将新值写回 SweepDemo 并替换工程中的对象。
	virtual TIErrorStatus OnPropertySet(std::vector<BPEntityP> const& refps, int index, PBBimUIPropertyItem const& item) override;
	// 结构树选中的是 BPData 而不是 BPEntity，这两个接口负责结构树属性的读取和写回。
	virtual void OnDataPropertyGet(std::vector<BPDataPtr> const& refps, PBBimUIProperyList& lst) override;
	virtual TIErrorStatus OnDataPropertySet(std::vector<BPDataPtr> const& refps, int index, PBBimUIPropertyItem const& item) override;
};
