#pragma once

#ifndef Demo_CREATE
#include "ExampleDef.h"
#endif

#ifndef PBM_CLASS_SWEEP_Demo_W
#define PBM_CLASS_SWEEP_Demo_W L"SweepDemo"
#endif

#ifndef PBM_CLASS_SWEEP_Demo
#define PBM_CLASS_SWEEP_Demo "SweepDemo"
#endif

/** @class
 *  @brief   扫掠体业务对象
 *  @note:  schema 只保存属性面板中的起点/中点/终点、截面半径、颜色和线宽，不再使用 路径点字符串字段。
 */
namespace DemoObject
{
	class SweepDemo;
	typedef SweepDemo const&          SweepDemoCR;
	typedef SweepDemo&                SweepDemoR;
	typedef SweepDemo*                SweepDemoP;
	typedef RefCountedPtr<SweepDemo>  SweepDemoPtr;

	class SweepDemo : public BIMBase::Data::BPGraphicElement
	{
		DefineSuper(BPGraphicElement)
	public:
		SweepDemo();
		~SweepDemo();

		GePoint3d getPathStartPoint() const;
		void setPathStartPoint(GePoint3dCR value);
		GePoint3d getPathMiddlePoint() const;
		void setPathMiddlePoint(GePoint3dCR value);
		GePoint3d getPathEndPoint() const;
		void setPathEndPoint(GePoint3dCR value);
		double getSectionRadius() const;
		void setSectionRadius(double value);
		int getColorRed() const;
		void setColorRed(int value);
		int getColorGreen() const;
		void setColorGreen(int value);
		int getColorBlue() const;
		void setColorBlue(int value);
		double getLineWeight() const;
		void setLineWeight(double value);

		void setPathPointArray(std::vector<GePoint3d> const& points);
		std::vector<GePoint3d> getPathPointArray() const;
		GePoint3d getPathPoint(int index) const;
		int getPathPointCount() const;

	protected:
		virtual Utf8String _getSchemaName() const override { return PBM_SCHEMA_Demo; };
		virtual Utf8String _getClassName() const override { return PBM_CLASS_SWEEP_Demo; };
		virtual ::p3d::P3DStatus _copyToData(BIMBase::Core::BPDataR instance, BIMBase::Core::BPProject& project) const override;
		virtual ::p3d::P3DStatus _initFromData(BIMBase::Core::BPDataCR instance) override;
		virtual BIMBase::Core::BPGraphicsPtr _createPhysicalGraphics(BIMBase::Core::BPProjectR project, BIMBase::PModelIdCR modelId, bool bIsDynamics) override;
		virtual BIMBase::BPSnapStatus _onSnap(BIMBase::Core::BPSnapContext& snapContext);

	private:
		IGeSolidBasePtr __createStraightSweepSolid(GePoint3dCR startPt, GePoint3dCR endPt) const;
		GeCurveArrayPtr __createCircleSection(GePoint3dCR origin, GeVec3dCR tangent) const;
		int __clampColor(int value) const;

	private:
		GePoint3d m_pathStartPoint;
		GePoint3d m_pathMiddlePoint;
		GePoint3d m_pathEndPoint;
		double m_dSectionRadius;
		int m_nColorRed;
		int m_nColorGreen;
		int m_nColorBlue;
		double m_dLineWeight;
		Demo_CREATE(SweepDemo);
	};
	Demo_EXTENSION(SweepDemo);
}
