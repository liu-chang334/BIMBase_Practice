#pragma once


class TestFrustumProperty :public IToolProperty
{
	enum FrustumPropName
	{
		BottomLength,
		BottomWidth,

		TopLength,
		TopWidth,

		Height,

		LineWidth,

		ColorR,
		ColorG,
		ColorB,

		ExtendProperty, //扩展属性
		CubePropCount
	};

public:
	TestFrustumProperty()=default;
	~TestFrustumProperty()=default;

	//获取属性并且在属性框显示
	virtual void OnPropertyGet(std::vector<BPEntityP> const& refps, PBBimUIProperyList& lst)  override;
	//设置属性框中的值
	virtual TIErrorStatus OnPropertySet(std::vector<BPEntityP> const& refps, int index, PBBimUIPropertyItem const& item) override;
};

