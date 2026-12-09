#pragma once

namespace DemoObject
{
	// 大作业的圆形截面扫掠体业务对象。
	// 这个类是所有功能的核心：schema 数据、几何生成、属性面板、夹点和通用编辑都会回到这里。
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

		CString getObjectName() const;
		void setObjectName(CString const& objectName);

		double getLength() const;
		void setLength(double length);

		double getSectionRadius() const;
		void setSectionRadius(double sectionRadius);

		int getColorRed() const;
		void setColorRed(int colorRed);

		int getColorGreen() const;
		void setColorGreen(int colorGreen);

		int getColorBlue() const;
		void setColorBlue(int colorBlue);

		int getLineWeight() const;
		void setLineWeight(int lineWeight);

		bool getShowPath() const;
		void setShowPath(bool showPath);

		// 用两个世界坐标点定义扫掠路径。
		// 内部会更新对象放置矩阵：原点放到起点，本地 X 轴指向终点，并把路径恢复为直线。
		void setPathByPoints(GePoint3d const& ptStart, GePoint3d const& ptEnd);
		// 用起点、弧上中点、终点定义路径。中点会被约束到弦中点所在的局部 Y/Z 平面。
		void setPathByThreePoints(GePoint3d const& ptStart, GePoint3d const& ptMiddle, GePoint3d const& ptEnd);
		// 只修改路径中点，起点和终点保持不变；输入点沿局部 X 的位移会被忽略。
		void setMiddlePoint(GePoint3d const& ptMiddle);
		bool isArcPath() const;
		// 这些点给属性面板和夹点编辑使用：起点/终点改路径，中点改圆弧，半径点改圆截面半径。
		GePoint3d getStartPoint() const;
		GePoint3d getEndPoint() const;
		GePoint3d getMiddlePoint() const;
		// 返回路径起点处的世界坐标切向，圆截面的法向应与它平行。
		GeVec3d getStartTangent() const;
		GePoint3d getRadiusGripPoint() const;

	protected:
		// 这两个名字必须和 Schema 编辑器中新建的 schema/class 保持一致。
		virtual Utf8String _getSchemaName() const override { return PBM_SCHEMA_Demo; };
		virtual Utf8String _getClassName() const override { return PBM_CLASS_SWEEP_Demo; };
		// 保存到工程时，把 C++ 成员变量写入 BPData/schema。
		virtual ::p3d::P3DStatus _copyToData(BIMBase::Core::BPDataR instance, BIMBase::Core::BPProject& project) const override;
		// 从工程中读取对象时，把 BPData/schema 还原成 C++ 成员变量。
		virtual ::p3d::P3DStatus _initFromData(BIMBase::Core::BPDataCR instance) override;
		// 根据当前属性创建真正显示在 BIMBase 视图中的圆形截面扫掠体。
		virtual BIMBase::Core::BPGraphicsPtr _createPhysicalGraphics(BIMBase::Core::BPProjectR project, BIMBase::PModelIdCR modelId, bool bIsDynamics) override;
		// 定义对象支持的捕捉点。
		virtual BIMBase::BPSnapStatus _onSnap(BIMBase::Core::BPSnapContext& snapContext);

	private:
		// 将本地坐标点转换为对象当前放置矩阵下的世界坐标点。
		GePoint3d __localToWorld(GePoint3d const& localPt) const;

	private:
		// 业务属性缓存，和 schema 字段一一对应。
		CString m_objectName;
		// m_chordLength 是起点到终点的直线距离；m_length 是直线或圆弧路径的真实长度。
		double m_chordLength;
		double m_length;
		// 圆弧中点保存在对象局部坐标中，x 始终等于弦长的一半。
		GePoint3d m_middlePointLocal;
		double m_sectionRadius;
		int m_colorRed;
		int m_colorGreen;
		int m_colorBlue;
		int m_lineWeight;
		bool m_showPath;

		Demo_CREATE(SweepDemo);
	};
	Demo_EXTENSION(SweepDemo);
}
