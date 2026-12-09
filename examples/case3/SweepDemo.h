#pragma once
/** @class
*  @brief   扫掠体业务对象
*  @author  wengjiangtao
*  @date    2026/6/1
*/

namespace DemoObject
{
	// 定义智能指针、引用等
	class SweepDemo;
	typedef SweepDemo const& SweepDemoCR;
	typedef SweepDemo& SweepDemoR;
	typedef SweepDemo* SweepDemoP;
	typedef RefCountedPtr<SweepDemo> SweepDemoPtr;

	class SweepDemo
		: public BIMBase::Data::BPGraphicElement
	{
		DefineSuper(BPGraphicElement)

	public:
		SweepDemo();
		~SweepDemo();

		// 获取路径长度
		double getPathLength() const;
		// 设置路径长度
		void setPathLength(double dPathLength);

		// 获取截面宽度
		double getSectionWidth() const;
		// 设置截面宽度
		void setSectionWidth(double dSectionWidth);

		// 获取截面高度
		double getSectionHeight() const;
		// 设置截面高度
		void setSectionHeight(double dSectionHeight);

		// 获取截面类型：0 表示矩形，1 表示圆形
		int getSectionType() const;
		// 设置截面类型：0 表示矩形，1 表示圆形
		void setSectionType(int nSectionType);

		// 获取是否闭合
		bool getIsClosed() const;
		// 设置是否闭合
		void setIsClosed(bool bIsClosed);

		// 获取材质名称
		Utf8String getMaterialName() const;
		// 设置材质名称
		void setMaterialName(Utf8StringCR strMaterialName);


		int getPathType() const;
		void setPathType(int nPathType);

	protected:
		// 获取 Schema 名称，必须和 Schema 编辑器中的 Schema 名一致
		virtual Utf8String _getSchemaName() const override { return PBM_SCHEMA_Demo; };

		// 获取 Class 名称，必须和 Schema 编辑器中的 SweepDemo 一致
		virtual Utf8String _getClassName() const override { return PBM_CLASS_SWEEP_Demo; };

		// 写数据：将 C++ 成员变量写入 Schema 数据
		virtual ::p3d::P3DStatus _copyToData(
			BIMBase::Core::BPDataR instance,
			BIMBase::Core::BPProject& project) const override;

		// 读数据：从 Schema 数据恢复 C++ 成员变量
		virtual ::p3d::P3DStatus _initFromData(
			BIMBase::Core::BPDataCR instance) override;

		// 创建几何造型
		virtual BIMBase::Core::BPGraphicsPtr _createPhysicalGraphics(
			BIMBase::Core::BPProjectR project,
			BIMBase::PModelIdCR modelId,
			bool bIsDynamics) override;

		// 设置捕捉点
		virtual BIMBase::BPSnapStatus _onSnap(
			BIMBase::Core::BPSnapContext& snapContext) override;

	private:
		// 路径长度
		double m_dPathLength;

		// 截面宽度
		double m_dSectionWidth;

		// 截面高度
		double m_dSectionHeight;

		// 截面类型：0 表示矩形，1 表示圆形
		int m_nSectionType;

		// 是否闭合
		bool m_bIsClosed;

		// 材质名称
		Utf8String m_strMaterialName;


		int m_nPathType; // 路径类型：0-直线，1-圆弧

		Demo_CREATE(SweepDemo);
	};

	Demo_EXTENSION(SweepDemo);
}