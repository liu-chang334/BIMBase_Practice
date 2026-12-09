#pragma once


class ToolLayoutTestFrustum : public BIMBase::Core::BPPrimitiveTool
{
	DefineSuper(BPPrimitiveTool)
public:
	ToolLayoutTestFrustum();
	~ToolLayoutTestFrustum();

	enum TestFrustumLayoutWay
	{
		OnePoint,//一点布置
		TwoPoint,    //两点绘制
		Multi,   //多点绘制
	};

protected:
	//工具ID
	virtual Utf8CP _getToolName() const override { return "layoutTestFrustum"; }

	//工具启动后响应函数，针对对话框修改
	virtual void _onPostInstall()  override;
	//重启工具响应函数
	virtual void _onRestartTool() override;


	//点击鼠标左键响应函数，针对对话框修改
	virtual bool _onDataButton(BIMBase::Core::BPBaseButtonEventCP) override;
	//点击鼠标右键响应函数
	virtual bool _onResetButton(BIMBase::Core::BPBaseButtonEventCP) override;

	//动态函数，针对对话框修改
	virtual void _onDynamicFrame(BIMBase::Core::BPBaseButtonEventCP) override;
	//鼠标移动响应函数，决定是否开启动态函数
	virtual bool _onModelMotion(BIMBase::Core::BPBaseButtonEventCP ev) override;

	//键盘按键响应函数，切换对话框选项
	virtual bool _onKeyTransition(bool wentDown, ::p3d::platform::P3DVirtualKey key, bool shiftIsDown, bool ctrlIsDown) override;


private:
	//向工程中增加棱台
	void __addFrustum(PModelId modelId);
	//单点布置时创建棱台数据
	void __createOnePtData(GePoint3d ptOri);
	//两点绘制时创建立方体数据
	void __createTwoPtData(GePoint3d ptOri, GePoint3d ptSecond);


	//向棱台类写入颜色
	void __initFrustumColor();

private:
	TestFrustumLayoutWay m_eNewLayoutWay;
	TestFrustumLayoutWay m_eOldLayoutWay;

	std::vector<GePoint3d> m_vctPts;
	DemoObject::TestFrustum m_TestFrustum;

	double m_fBottomLength;
	double m_fBottomWidth;

	double m_fTopLength;
	double m_fTopWidth;

	double m_fHeight;

	int m_nLineWidth;

	int m_nColorR;
	int m_nColorG;
	int m_nColorB;
};



