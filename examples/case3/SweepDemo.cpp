#include "stdafx.h"
#include "SweepDemo.h"

// 这些 PropertyName 必须和 Schema 编辑器里的 PropertyName 完全一致
#define Property_PathLength       "PathLength"
#define Property_SectionWidth     "SectionWidth"
#define Property_SectionHeight    "SectionHeight"
#define Property_SectionType      "SectionType"
#define Property_IsClosed         "IsClosed"
#define Property_MaterialName     "MaterialName"
#define Property_PathType "PathType"

using namespace DemoObject;

SweepDemo::SweepDemo()
{
	// 默认路径长度
	m_dPathLength = 5000.0;

	// 默认截面尺寸
	m_dSectionWidth = 800.0;
	m_dSectionHeight = 800.0;

	// 默认截面类型：0 表示矩形，1 表示圆形
	m_nSectionType = 1;

	// 默认路径类型：0 表示直线，1 表示圆弧
	m_nPathType = 0;

	// 默认不闭合
	m_bIsClosed = false;

	// 默认材质名称
	m_strMaterialName = "Default";
}


SweepDemo::~SweepDemo()
{
}

double SweepDemo::getPathLength() const
{
	return m_dPathLength;
}

void SweepDemo::setPathLength(double dPathLength)
{
	m_dPathLength = dPathLength;
}

double SweepDemo::getSectionWidth() const
{
	return m_dSectionWidth;
}

void SweepDemo::setSectionWidth(double dSectionWidth)
{
	m_dSectionWidth = dSectionWidth;
}

double SweepDemo::getSectionHeight() const
{
	return m_dSectionHeight;
}

void SweepDemo::setSectionHeight(double dSectionHeight)
{
	m_dSectionHeight = dSectionHeight;
}

int SweepDemo::getSectionType() const
{
	return m_nSectionType;
}

void SweepDemo::setSectionType(int nSectionType)
{
	m_nSectionType = nSectionType;
}

bool SweepDemo::getIsClosed() const
{
	return m_bIsClosed;
}

void SweepDemo::setIsClosed(bool bIsClosed)
{
	m_bIsClosed = bIsClosed;
}

Utf8String SweepDemo::getMaterialName() const
{
	return m_strMaterialName;
}

void SweepDemo::setMaterialName(Utf8StringCR strMaterialName)
{
	m_strMaterialName = strMaterialName;
}

int SweepDemo::getPathType() const
{
	return m_nPathType;
}

void SweepDemo::setPathType(int nPathType)
{
	m_nPathType = nPathType;
}



::p3d::P3DStatus SweepDemo::_copyToData(
	BIMBase::Core::BPDataR instance,
	BIMBase::Core::BPProject& project) const
{
	if (T_Super::_copyToData(instance, project) != P3DStatus::SUCCESS)
		return ERROR;

	P3DStatus status;

	status = instance.setValue(Property_PathLength, BPValue(this->getPathLength()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_SectionWidth, BPValue(this->getSectionWidth()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_SectionHeight, BPValue(this->getSectionHeight()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_SectionType, BPValue(this->getSectionType()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_IsClosed, BPValue(this->getIsClosed()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_MaterialName, BPValue(this->getMaterialName()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_PathType, BPValue(this->getPathType()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	return SUCCESS;
}

::p3d::P3DStatus SweepDemo::_initFromData(BIMBase::Core::BPDataCR instance)
{
	if (T_Super::_initFromData(instance) != P3DStatus::SUCCESS)
		return ERROR;

	BPValue value;
	P3DStatus status;

	status = instance.getValue(value, Property_PathLength);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setPathLength(value.getDouble());

	status = instance.getValue(value, Property_SectionWidth);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setSectionWidth(value.getDouble());

	status = instance.getValue(value, Property_SectionHeight);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setSectionHeight(value.getDouble());

	status = instance.getValue(value, Property_SectionType);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setSectionType(value.getInteger());

	status = instance.getValue(value, Property_IsClosed);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setIsClosed(value.getBoolean());

	status = instance.getValue(value, Property_PathType);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setPathType(value.getInteger());

	// MaterialName 是 string 类型。
	// 当前 SDK 的 BPValue 没有 getUtf8CP()，先保留默认值，后续找到字符串读取接口后再打开。
	// status = instance.getValue(value, Property_MaterialName);
	// if (P3DStatus::SUCCESS != status)
	// 	return ERROR;
	// setMaterialName(value.getUtf8CP());

	return SUCCESS;
}

BIMBase::Core::BPGraphicsPtr SweepDemo::_createPhysicalGraphics(
	BIMBase::Core::BPProjectR project,
	BIMBase::PModelIdCR modelId,
	bool bIsDynamics)
{
	BPModelPtr ptrModel = project.getModelById(modelId);
	if (ptrModel.isNull())
		return nullptr;

	BPGraphicsPtr ptrGraphic = ptrModel->createPhysicalGraphics();
	if (ptrGraphic.isNull())
		return nullptr;

	double dPathLength = getPathLength();
	double dWidth = getSectionWidth();
	double dHeight = getSectionHeight();

	if (dPathLength < 100.0)
		dPathLength = 1000.0;

	if (dWidth < 10.0)
		dWidth = 200.0;

	if (dHeight < 10.0)
		dHeight = 200.0;

	// ============================================================
	// PathType = 0：直线扫掠
	// ============================================================
	if (getPathType() == 0)
	{
		// ------------------------------------------------------------
		// SectionType = 1：圆形截面，直线圆管/圆柱扫掠
		// ------------------------------------------------------------
		if (getSectionType() == 1)
		{
			double dRadiusSection = min(dWidth, dHeight) / 2.0;
			if (dRadiusSection < 5.0)
				dRadiusSection = 50.0;

			// 圆截面放在局部 YZ 平面，沿局部 X 方向拉伸
			GeEllipse3d ellipse = GeEllipse3d::createByPoints(
				GePoint3d::create(0, 0, 0),
				GePoint3d::create(0, dRadiusSection, 0),
				GePoint3d::create(0, 0, dRadiusSection),
				0,
				360);

			IGeCurveBasePtr ptrCircle = IGeCurveBase::createEllipse(ellipse);
			if (ptrCircle == nullptr)
				return nullptr;

			GeCurveArrayPtr ptrSection = GeCurveArray::create(GeCurveArray::BOUNDARY_TYPE_Outer);
			ptrSection->add(ptrCircle);

			GeExtrusionInfo extrusionInfo(
				ptrSection,
				GeVec3d::create(dPathLength, 0, 0),
				true);

			IGeSolidBasePtr ptrSolid = IGeSolidBase::createGeExtrusion(extrusionInfo);
			if (!ptrSolid.isValid())
				return nullptr;

			ptrGraphic->addGeSolidBase(*ptrSolid);
			return ptrGraphic;
		}

		// ------------------------------------------------------------
		// SectionType = 0：矩形截面，直线矩形扫掠
		// ------------------------------------------------------------
		GeCurveArrayPtr ptrOutLines = GeCurveArray::create(GeCurveArray::BOUNDARY_TYPE_Outer);
		pvector<GePoint3d> pts;

		// 矩形截面放在局部 YZ 平面，沿局部 X 方向拉伸
		pts.push_back(GePoint3d::create(0, -dWidth / 2.0, 0));
		pts.push_back(GePoint3d::create(0, dWidth / 2.0, 0));
		pts.push_back(GePoint3d::create(0, dWidth / 2.0, dHeight));
		pts.push_back(GePoint3d::create(0, -dWidth / 2.0, dHeight));
		pts.push_back(GePoint3d::create(0, -dWidth / 2.0, 0));

		IGeCurveBasePtr ptrLine = IGeCurveBase::createLineString(pts);
		ptrOutLines->push_back(ptrLine);

		GeExtrusionInfo extrusionInfo(
			ptrOutLines,
			GeVec3d::create(dPathLength, 0, 0),
			true);

		IGeSolidBasePtr ptrExtrusion = IGeSolidBase::createGeExtrusion(extrusionInfo);
		if (!ptrExtrusion.isValid())
			return nullptr;

		ptrGraphic->addGeSolidBase(*ptrExtrusion);
		return ptrGraphic;
	}

	// ============================================================
	// PathType = 1：圆弧扫掠
	// 当前用多段短直线近似圆弧扫掠
	// ============================================================

	const double dPiValue = 3.14159265358979323846;

	// 当前先固定为 90 度圆弧
	double dArcAngle = dPiValue / 2.0;

	// 弧长 = 半径 * 弧度，所以半径 = 弧长 / 弧度
	double dRadius = dPathLength / dArcAngle;

	// 分段数量越多，圆弧越平滑
	int nSegmentCount = 32;

	for (int i = 0; i < nSegmentCount; ++i)
	{
		double dAngle0 = dArcAngle * i / nSegmentCount;
		double dAngle1 = dArcAngle * (i + 1) / nSegmentCount;

		GePoint3d pt0 = GePoint3d::create(
			dRadius * sin(dAngle0),
			dRadius * (1.0 - cos(dAngle0)),
			0);

		GePoint3d pt1 = GePoint3d::create(
			dRadius * sin(dAngle1),
			dRadius * (1.0 - cos(dAngle1)),
			0);

		double dSegmentLength = pt0.distance(pt1);
		if (dSegmentLength < 0.001)
			continue;

		// 当前小段的方向作为局部 X 轴
		GeVec3d vecX = GeVec3d::createByStartEndNormalize(pt0, pt1);
		GeVec3d vecZ = GeVec3d::create(0, 0, 1);
		GeVec3d vecY = vecZ ^ vecX;

		GeTransform trans = GeTransform::createByOriginAndVectors(pt0, vecX, vecY, vecZ);

		// ------------------------------------------------------------
		// SectionType = 1：圆形截面，圆弧圆管
		// ------------------------------------------------------------
		if (getSectionType() == 1)
		{
			double dRadiusSection = min(dWidth, dHeight) / 2.0;
			if (dRadiusSection < 5.0)
				dRadiusSection = 50.0;

			GeEllipse3d ellipse = GeEllipse3d::createByPoints(
				GePoint3d::create(0, 0, 0),
				GePoint3d::create(0, dRadiusSection, 0),
				GePoint3d::create(0, 0, dRadiusSection),
				0,
				360);

			IGeCurveBasePtr ptrCircle = IGeCurveBase::createEllipse(ellipse);
			if (ptrCircle == nullptr)
				continue;

			GeCurveArrayPtr ptrSection = GeCurveArray::create(GeCurveArray::BOUNDARY_TYPE_Outer);
			ptrSection->add(ptrCircle);

			GeExtrusionInfo extrusionInfo(
				ptrSection,
				GeVec3d::create(dSegmentLength, 0, 0),
				true);

			IGeSolidBasePtr ptrSolid = IGeSolidBase::createGeExtrusion(extrusionInfo);
			if (!ptrSolid.isValid())
				continue;

			BPGraphicsPtr ptrSegmentGraphic = ptrModel->createPhysicalGraphics();
			if (ptrSegmentGraphic.isNull())
				continue;

			ptrSegmentGraphic->addGeSolidBase(*ptrSolid);

			// 把小段从局部坐标变换到圆弧对应位置
			BPGraphicsUtils::transformPhysicalGraphics(*ptrSegmentGraphic, trans);

			// 合并到最终图形
			BPGraphicsUtils::copyPhysicalGraphics(*ptrGraphic, *ptrSegmentGraphic);

			continue;
		}

		// ------------------------------------------------------------
		// SectionType = 0：矩形截面，圆弧矩形扫掠
		// ------------------------------------------------------------
		GeCurveArrayPtr ptrOutLines = GeCurveArray::create(GeCurveArray::BOUNDARY_TYPE_Outer);
		pvector<GePoint3d> pts;

		pts.push_back(GePoint3d::create(0, -dWidth / 2.0, 0));
		pts.push_back(GePoint3d::create(0, dWidth / 2.0, 0));
		pts.push_back(GePoint3d::create(0, dWidth / 2.0, dHeight));
		pts.push_back(GePoint3d::create(0, -dWidth / 2.0, dHeight));
		pts.push_back(GePoint3d::create(0, -dWidth / 2.0, 0));

		IGeCurveBasePtr ptrLine = IGeCurveBase::createLineString(pts);
		ptrOutLines->push_back(ptrLine);

		GeExtrusionInfo extrusionInfo(
			ptrOutLines,
			GeVec3d::create(dSegmentLength, 0, 0),
			true);

		IGeSolidBasePtr ptrExtrusion = IGeSolidBase::createGeExtrusion(extrusionInfo);
		if (!ptrExtrusion.isValid())
			continue;

		BPGraphicsPtr ptrSegmentGraphic = ptrModel->createPhysicalGraphics();
		if (ptrSegmentGraphic.isNull())
			continue;

		ptrSegmentGraphic->addGeSolidBase(*ptrExtrusion);

		// 把小段从局部坐标变换到圆弧对应位置
		BPGraphicsUtils::transformPhysicalGraphics(*ptrSegmentGraphic, trans);

		// 合并到最终图形
		BPGraphicsUtils::copyPhysicalGraphics(*ptrGraphic, *ptrSegmentGraphic);
	}

	return ptrGraphic;
}


BIMBase::BPSnapStatus SweepDemo::_onSnap(
	BIMBase::Core::BPSnapContext& snapContext)
{
	BPSnapMode snapMode = snapContext.getSnapMode();

	p3d::platform::BPSnapPathImpP pSnapPath = snapContext.getSnapPath();
	if (NULL == pSnapPath)
		return BPSnapStatus::eDisabled;

	bool forceHot = false;
	GePoint3d hitPoint;

	switch (snapMode)
	{
	case BPSnapMode::MidPoint:
	{
		// 捕捉路径中点
		GePoint3d ptMiddle = GePoint3d::create(getPathLength() / 2.0, 0, 0);

		// 局部坐标转世界坐标
		GeTransform trans = getPlacement().toTransform();
		trans.multiply(ptMiddle);
		hitPoint = ptMiddle;

		snapContext.setSnapInfo(0, snapMode, hitPoint, forceHot, true, 0, NULL);
		return BPSnapStatus::eSuccess;
	}
	break;
	}

	return BPSnapStatus::eNotSnappable;
}


