#include "stdafx.h"
#include "SweepDemo.h"

// schema 字段必须和 DemoSchema_leuJjR:SweepDemo 中的属性名称完全一致。
#define Property_PathStartX                    "PathStartX"
#define Property_PathStartY                    "PathStartY"
#define Property_PathStartZ                    "PathStartZ"
#define Property_PathMiddleX                   "PathMiddleX"
#define Property_PathMiddleY                   "PathMiddleY"
#define Property_PathMiddleZ                   "PathMiddleZ"
#define Property_PathEndX                      "PathEndX"
#define Property_PathEndY                      "PathEndY"
#define Property_PathEndZ                      "PathEndZ"
#define Property_SectionRadius                 "SectionRadius"
#define Property_ColorRed                      "ColorRed"
#define Property_ColorGreen                    "ColorGreen"
#define Property_ColorBlue                     "ColorBlue"
#define Property_LineWeight                    "LineWeight"

using namespace DemoObject;

namespace
{
	// 按截图要求，业务数据只保留起点/中点/终点；布置、夹点、通用编辑传入的点列在这里折算为三个控制点。
	void resolveThreeControlPoints(std::vector<GePoint3d> const& points, GePoint3dR startPt, GePoint3dR middlePt, GePoint3dR endPt)
	{
		if (points.empty())
		{
			startPt = GePoint3d::create(0, 0, 0);
			middlePt = GePoint3d::create(1500, 0, 0);
			endPt = GePoint3d::create(3000, 0, 0);
			return;
		}

		startPt = points.front();
		if (points.size() == 1)
		{
			endPt = startPt + GeVec3d::create(3000, 0, 0);
			middlePt = GePoint3d::create((startPt.x + endPt.x) / 2.0, (startPt.y + endPt.y) / 2.0, (startPt.z + endPt.z) / 2.0);
			return;
		}

		endPt = points.back();
		if (points.size() == 2)
		{
			middlePt = GePoint3d::create((startPt.x + endPt.x) / 2.0, (startPt.y + endPt.y) / 2.0, (startPt.z + endPt.z) / 2.0);
			return;
		}

		middlePt = points[points.size() / 2];
	}


	bool isMiddlePointOnStraightPath(std::vector<GePoint3d> const& points)
	{
		if (points.size() != 3)
			return false;
		GePoint3d mid = GePoint3d::create((points[0].x + points[2].x) / 2.0, (points[0].y + points[2].y) / 2.0, (points[0].z + points[2].z) / 2.0);
		return mid.distance(points[1]) < 1.0e-6;
	}

	void getSectionFrame(GeVec3dCR tangent, GeVec3dR vecY, GeVec3dR vecZ)
	{
		GeVec3d vecX = tangent;
		if (vecX.normalize() < 1.0e-8)
			vecX = GeVec3d::create(1, 0, 0);
		GeVec3d up = GeVec3d::create(0, 0, 1);
		if ((vecX ^ up).normalize() < 1.0e-8)
			up = GeVec3d::create(0, 1, 0);
		vecY = up ^ vecX;
		if (vecY.normalize() < 1.0e-8)
			vecY = GeVec3d::create(0, 1, 0);
		vecZ = vecX ^ vecY;
		if (vecZ.normalize() < 1.0e-8)
			vecZ = GeVec3d::create(0, 0, 1);
	}

}

SweepDemo::SweepDemo()
{
	m_pathStartPoint = GePoint3d::create(0, 0, 0);
	m_pathMiddlePoint = GePoint3d::create(1500, 0, 0);
	m_pathEndPoint = GePoint3d::create(3000, 0, 0);
	m_dSectionRadius = 200;
	m_nColorRed = 0;
	m_nColorGreen = 0;
	m_nColorBlue = 0;
	m_dLineWeight = 0;
}

SweepDemo::~SweepDemo()
{
}

GePoint3d SweepDemo::getPathStartPoint() const { return m_pathStartPoint; }
void SweepDemo::setPathStartPoint(GePoint3dCR value) { m_pathStartPoint = value; }
GePoint3d SweepDemo::getPathMiddlePoint() const { return m_pathMiddlePoint; }
void SweepDemo::setPathMiddlePoint(GePoint3dCR value) { m_pathMiddlePoint = value; }
GePoint3d SweepDemo::getPathEndPoint() const { return m_pathEndPoint; }
void SweepDemo::setPathEndPoint(GePoint3dCR value) { m_pathEndPoint = value; }
double SweepDemo::getSectionRadius() const { return m_dSectionRadius; }
void SweepDemo::setSectionRadius(double value) { m_dSectionRadius = value > 1.0e-6 ? value : 200; }
int SweepDemo::getColorRed() const { return m_nColorRed; }
void SweepDemo::setColorRed(int value) { m_nColorRed = __clampColor(value); }
int SweepDemo::getColorGreen() const { return m_nColorGreen; }
void SweepDemo::setColorGreen(int value) { m_nColorGreen = __clampColor(value); }
int SweepDemo::getColorBlue() const { return m_nColorBlue; }
void SweepDemo::setColorBlue(int value) { m_nColorBlue = __clampColor(value); }
double SweepDemo::getLineWeight() const { return m_dLineWeight; }
void SweepDemo::setLineWeight(double value)
{
	// 线宽最终写入图元 weight，限制到平台常用范围，避免负数转换为无效 UInt32。
	if (value < 0)
		m_dLineWeight = 0;
	else if (value > 64)
		m_dLineWeight = 64;
	else
		m_dLineWeight = value;
}

void SweepDemo::setPathPointArray(std::vector<GePoint3d> const& points)
{
	resolveThreeControlPoints(points, m_pathStartPoint, m_pathMiddlePoint, m_pathEndPoint);
}

std::vector<GePoint3d> SweepDemo::getPathPointArray() const
{
	std::vector<GePoint3d> points;
	points.push_back(m_pathStartPoint);
	points.push_back(m_pathMiddlePoint);
	points.push_back(m_pathEndPoint);
	return points;
}

GePoint3d SweepDemo::getPathPoint(int index) const
{
	std::vector<GePoint3d> points = getPathPointArray();
	if (index < 0 || index >= (int)points.size())
		return GePoint3d::createByZero();
	return points[index];
}

int SweepDemo::getPathPointCount() const
{
	return (int)getPathPointArray().size();
}

::p3d::P3DStatus SweepDemo::_copyToData(BIMBase::Core::BPDataR instance, BIMBase::Core::BPProject& project) const
{
	if (T_Super::_copyToData(instance, project) != P3DStatus::SUCCESS)
		return ERROR;

	P3DStatus status;
	// 只写入 schema 中真实存在的截图属性，保证结构树和对象数据定义完全一致。
	status = instance.setValue(Property_PathStartX, BPValue(m_pathStartPoint.x));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathStartY, BPValue(m_pathStartPoint.y));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathStartZ, BPValue(m_pathStartPoint.z));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathMiddleX, BPValue(m_pathMiddlePoint.x));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathMiddleY, BPValue(m_pathMiddlePoint.y));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathMiddleZ, BPValue(m_pathMiddlePoint.z));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathEndX, BPValue(m_pathEndPoint.x));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathEndY, BPValue(m_pathEndPoint.y));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_PathEndZ, BPValue(m_pathEndPoint.z));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_SectionRadius, BPValue(getSectionRadius()));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_ColorRed, BPValue(getColorRed()));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_ColorGreen, BPValue(getColorGreen()));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_ColorBlue, BPValue(getColorBlue()));
	if (P3DStatus::SUCCESS != status) return ERROR;
	status = instance.setValue(Property_LineWeight, BPValue(getLineWeight()));
	if (P3DStatus::SUCCESS != status) return ERROR;
	return SUCCESS;
}

::p3d::P3DStatus SweepDemo::_initFromData(BIMBase::Core::BPDataCR instance)
{
	if (T_Super::_initFromData(instance) != P3DStatus::SUCCESS)
		return ERROR;

	BPValue value;
	P3DStatus status;
	// 严格按 schema 读取截图中的 14 个字段；字段缺失说明 schema 与代码不一致，应直接返回失败。
	status = instance.getValue(value, Property_PathStartX);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathStartPoint.x = value.getDouble();
	status = instance.getValue(value, Property_PathStartY);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathStartPoint.y = value.getDouble();
	status = instance.getValue(value, Property_PathStartZ);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathStartPoint.z = value.getDouble();
	status = instance.getValue(value, Property_PathMiddleX);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathMiddlePoint.x = value.getDouble();
	status = instance.getValue(value, Property_PathMiddleY);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathMiddlePoint.y = value.getDouble();
	status = instance.getValue(value, Property_PathMiddleZ);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathMiddlePoint.z = value.getDouble();
	status = instance.getValue(value, Property_PathEndX);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathEndPoint.x = value.getDouble();
	status = instance.getValue(value, Property_PathEndY);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathEndPoint.y = value.getDouble();
	status = instance.getValue(value, Property_PathEndZ);
	if (P3DStatus::SUCCESS != status) return ERROR;
	m_pathEndPoint.z = value.getDouble();
	status = instance.getValue(value, Property_SectionRadius);
	if (P3DStatus::SUCCESS != status) return ERROR;
	setSectionRadius(value.getDouble());
	status = instance.getValue(value, Property_ColorRed);
	if (P3DStatus::SUCCESS != status) return ERROR;
	setColorRed(value.getInteger());
	status = instance.getValue(value, Property_ColorGreen);
	if (P3DStatus::SUCCESS != status) return ERROR;
	setColorGreen(value.getInteger());
	status = instance.getValue(value, Property_ColorBlue);
	if (P3DStatus::SUCCESS != status) return ERROR;
	setColorBlue(value.getInteger());
	status = instance.getValue(value, Property_LineWeight);
	if (P3DStatus::SUCCESS != status) return ERROR;
	setLineWeight(value.getDouble());
	return SUCCESS;
}

BIMBase::Core::BPGraphicsPtr SweepDemo::_createPhysicalGraphics(BIMBase::Core::BPProjectR project, BIMBase::PModelIdCR modelId, bool bIsDynamics)
{
	BPModelPtr ptrModel = project.getModelById(modelId);
	if (ptrModel.isNull())
		return nullptr;
	BPGraphicsPtr ptrGraphic = ptrModel->createPhysicalGraphics();
	if (ptrGraphic.isNull())
		return nullptr;

	// 路径由起点/中点/终点三个 schema 字段组成；连续重复点会导致零长段，生成前先过滤。
	std::vector<GePoint3d> rawControlPoints = getPathPointArray();
	pvector<GePoint3d> sweepPathPoints;
	for (size_t i = 0; i < rawControlPoints.size(); ++i)
	{
		if (!sweepPathPoints.empty() && sweepPathPoints.back().almostEqual(rawControlPoints[i]))
			continue;
		sweepPathPoints.push_back(rawControlPoints[i]);
	}
	if (sweepPathPoints.size() < 2)
		return ptrGraphic;

	// 两点直线布置会被数据层补成“起点/中点/终点”，中点在直线上时仍按直线扫掠，避免产生不必要的弯曲。
	if (sweepPathPoints.size() == 3)
	{
		std::vector<GePoint3d> checkPoints;
		checkPoints.push_back(sweepPathPoints[0]);
		checkPoints.push_back(sweepPathPoints[1]);
		checkPoints.push_back(sweepPathPoints[2]);
		if (isMiddlePointOnStraightPath(checkPoints))
		{
			GePoint3d startPt = sweepPathPoints.front();
			GePoint3d endPt = sweepPathPoints.back();
			sweepPathPoints.clear();
			sweepPathPoints.push_back(startPt);
			sweepPathPoints.push_back(endPt);
		}
	}

	if (sweepPathPoints.size() == 2)
	{
		// 两点路径用于首点后的动态预览和截面布置默认直管，走直线拉伸，避免 B 样条扫掠接口在两点时失效。
		IGeSolidBasePtr ptrSolid = __createStraightSweepSolid(sweepPathPoints.front(), sweepPathPoints.back());
		if (!ptrSolid.isNull())
			ptrGraphic->addGeSolidBase(*ptrSolid);
		return ptrGraphic;
	}

	GeSweptBodyInfo sweptInfo;
	// 三点路径使用 SDK 的圆管路径扫掠接口，避免手工多截面放样时截面点对应关系翻转导致局部打结。
	if (GeSweptBodyInfo::createBPRoundPipeBsplineLoftByInterpolation(sweptInfo, sweepPathPoints, getSectionRadius(), 3))
	{
		IGeSolidBasePtr ptrSolid = IGeSolidBase::createGeSweptBody(sweptInfo);
		if (!ptrSolid.isNull())
			ptrGraphic->addGeSolidBase(*ptrSolid);
	}
	return ptrGraphic;
}

BIMBase::BPSnapStatus SweepDemo::_onSnap(BIMBase::Core::BPSnapContext& snapContext)
{
	BPSnapMode snapMode = snapContext.getSnapMode();
	p3d::platform::BPSnapPathImpP pSnapPath = snapContext.getSnapPath();
	if (NULL == pSnapPath)
		return BPSnapStatus::eDisabled;

	std::vector<GePoint3d> pathPoints = getPathPointArray();
	if (pathPoints.empty())
		return BPSnapStatus::eNotSnappable;

	bool forceHot = false;
	GePoint3d hitPoint = pathPoints.front();
	if (snapMode == BPSnapMode::MidPoint && pathPoints.size() > 1)
		hitPoint = pathPoints[pathPoints.size() / 2];
	snapContext.setSnapInfo(0, snapMode, hitPoint, forceHot, true, 0, NULL);
	return BPSnapStatus::eSuccess;
}


IGeSolidBasePtr SweepDemo::__createStraightSweepSolid(GePoint3dCR startPt, GePoint3dCR endPt) const
{
	GeVec3d sweepVec = endPt - startPt;
	GeVec3d tangent = sweepVec;
	if (tangent.normalize() < 1.0e-8)
		return nullptr;
	GeCurveArrayPtr startSection = __createCircleSection(startPt, tangent);
	if (startSection.isNull())
		return nullptr;

	// 两点路径本质是直管，用“截面 + 拉伸向量”比两截面放样更稳定，首点动态预览也走这条路径。
	GeExtrusionInfo extrusionInfo(startSection, sweepVec, true);
	IGeSolidBasePtr ptrSolid = IGeSolidBase::createGeExtrusion(extrusionInfo);
	if (!ptrSolid.isNull())
		return ptrSolid;

	// 个别 SDK 环境下任意方向拉伸可能失败，保留同向截面放样作为兜底。
	GeCurveArrayPtr endSection = __createCircleSection(endPt, tangent);
	if (endSection.isNull())
		return nullptr;
	pvector<GeCurveArrayPtr> sectionCurves;
	sectionCurves.push_back(startSection);
	sectionCurves.push_back(endSection);
	GeRuledSweepInfo ruledSweepInfo(sectionCurves, true);
	return IGeSolidBase::createGeRuledSweep(ruledSweepInfo);
}

GeCurveArrayPtr SweepDemo::__createCircleSection(GePoint3dCR origin, GeVec3dCR tangent) const
{
	GeVec3d vecY, vecZ;
	getSectionFrame(tangent, vecY, vecZ);
	pvector<GePoint3d> pts;
	const int nSeg = 24;
	for (int i = 0; i < nSeg; ++i)
	{
		double angle = 2.0 * PI * i / nSeg;
		GePoint3d pt = origin + vecY * (cos(angle) * getSectionRadius()) + vecZ * (sin(angle) * getSectionRadius());
		pts.push_back(pt);
	}
	// createLinestringArray 的第三个参数会闭合轮廓，这里不重复首点，避免产生零长边。
	return GeCurveArray::createLinestringArray(pts, GeCurveArray::BOUNDARY_TYPE_Outer, true);
}

int SweepDemo::__clampColor(int value) const
{
	if (value < 0) return 0;
	if (value > 255) return 255;
	return value;
}
