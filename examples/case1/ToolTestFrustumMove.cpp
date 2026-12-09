#include "stdafx.h"
#include "TestFrustum.h"
#include "ToolTestFrustumMove.h"




void ToolTestFrustumMove::Move(std::vector<BPEntityPtr> const& refps, GeTransformCR transform)
{
	//用于测试自己的move有没有加载上
	//AfxMessageBox(L"Hello BIMBase！");
	for (BPEntityPtr ptrRef : refps)
	{
		if (ptrRef.isNull())
			continue;
		//根据传入的BPEntity信息获取对象实例
		BIMBase::Core::BPDataPtr ptrData = BPDataUtil::getDataOnEntity(*ptrRef);
		if (!ptrData.isValid())
			continue;

		//可以尝试改为TestFrustum的基类以写成通用移动代码
		DemoObject::TestFrustum pbFrustum;
		pbFrustum.initFromData(*ptrData);

		//选中的乘以移动的转换矩阵，移动到点击的位置
		pbFrustum.onTransform(transform);

		//新位置的替换旧位置的
		pbFrustum.replaceInProject(*ptrRef->getBPProject());

	}
}


//注册移动
class TestFrustumMoveFactory :public IToolInterfaceFactory
{
public:
	virtual IToolInterface* CreateInterface() override
	{
		ToolTestFrustumMove* p = new ToolTestFrustumMove();
		p->AddRef();
		return p;
	}
};
static TestFrustumMoveFactory s_TestFrustumMoveFactory;


AutoDoRegisterFunctionsBegin
PBBimToolsInterfaceManager::RegisterFactory(PBM_CLASS_TEST_FRUSTUM, IToolNameMove, &s_TestFrustumMoveFactory);
AutoDoRegisterFunctionsEnd

