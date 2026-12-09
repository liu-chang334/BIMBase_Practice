#pragma once


namespace DemoObject
{
	//定义智能指针、引用等
	class TestFrustum;
	typedef TestFrustum const& TestFrustumCR;
	typedef TestFrustum& TestFrustumR;
	typedef TestFrustum* TestFrustumP;
	typedef RefCountedPtr<TestFrustum>  TestFrustumPtr;

	class TestFrustum : public BIMBase::Data::BPGraphicElement
	{

		DefineSuper(BPGraphicElement)

	public:
		TestFrustum();
		~TestFrustum();


		double getBottomWidth() const { return m_fBottomWidth; };
		void setBottomWidth(double fWidth) { m_fBottomWidth = fWidth; };

		double getBottomLength() const { return m_fBottomLength; };
		void setBottomLength(double fLength) { m_fBottomLength = fLength; };

		double getTopWidth() const { return m_fTopWidth; };
		void setTopWidth(double fWidth) { m_fTopWidth = fWidth; };

		double getTopLength() const { return m_fTopLength; };
		void setTopLength(double fLength) { m_fTopLength = fLength; };

		double getHeight() const { return m_fHeight; };
		void setHeight(double fHeight) { m_fHeight= fHeight; };

		int getLineWidth() const { return m_nLineWidth; };
		void setLineWidth(int fLineWidth) { m_nLineWidth = fLineWidth; };


		int getColorR() const { return m_nColorR; };
		void setColorR(int nColorR) { m_nColorR = nColorR; };

		int getColorG() const { return m_nColorG; };
		void setColorG(int nColorG) { m_nColorG = nColorG; };

		int getColorB() const { return m_nColorB; };
		void setColorB(int nColorB) { m_nColorB = nColorB; };


		//GePoint3d BottomCenterP() const { return getPlacement().getOrigin(); };
		GePoint3d BottomCenterP() const;
		GePoint3d TopCenterP() const;

	protected:


		virtual Utf8String	 _getSchemaName() const override { return PBM_SCHEMA_Demo; };
		virtual Utf8String	 _getClassName() const override { return PBM_CLASS_TEST_FRUSTUM; };

		//写数据
		virtual ::p3d::P3DStatus _copyToData(BIMBase::Core::BPDataR instance, BIMBase::Core::BPProject& project) const override;
		//读数据
		virtual ::p3d::P3DStatus _initFromData(BIMBase::Core::BPDataCR	instance) override;
		//创建几何造型
		virtual BIMBase::Core::BPGraphicsPtr _createPhysicalGraphics(BIMBase::Core::BPProjectR project, BIMBase::PModelIdCR modelId, bool bIsDynamics) override;


	private:
		double m_fBottomLength;
		double m_fBottomWidth;
		
		double m_fTopLength;
		double m_fTopWidth;

		double m_fHeight;

		int m_nLineWidth;

		int m_nColorR;
		int m_nColorG;
		int m_nColorB;

		Demo_CREATE(TestFrustum);
	};
	Demo_EXTENSION(TestFrustum);
}

//对工具进行注册
void MakeTestFrustumWch();


/*
AutoDoRegisterFunctionsBegin
BIMBase::BPToolsManager::registerFun(_T("MakeTestFrustumWch"), &MakeTestFrustumWch);
AutoDoRegisterFunctionsEnd

*/