#include "stdafx.h"
#include "SweepDemo.h"

// 这些字符串必须和 Schema 编辑器中的属性名完全一致。
// _copyToData 写入这些字段，_initFromData 再按同名字段读回来。
#define Property_ObjectName    "ObjectName"
#define Property_StartPoint    "StartPoint"
#define Property_MiddlePoint   "MiddlePoint"
#define Property_EndPoint      "EndPoint"
#define Property_Length        "Length"
#define Property_SectionRadius "SectionRadius"
#define Property_ColorRed      "ColorRed"
#define Property_ColorGreen    "ColorGreen"
#define Property_ColorBlue     "ColorBlue"
#define Property_LineWeight    "LineWeight"
#define Property_ShowPath      "ShowPath"

using namespace DemoObject;

// 对外部输入做范围保护，避免半径、长度、颜色等值异常导致几何创建失败。
static double ClampDoubleValue(double value, double minValue, double maxValue)
{
	return max(minValue, min(maxValue, value));
}

static int ClampIntValue(int value, int minValue, int maxValue)
{
	return max(minValue, min(maxValue, value));
}

// 根据起点和终点建立扫掠体的本地坐标系。
// 约定：本地 X 轴沿扫掠路径方向，本地 Y/Z 平面放圆形截面。
static void BuildSweepFrame(GePoint3d const& ptStart, GePoint3d const& ptEnd, GeVec3d& vecX, GeVec3d& vecY, GeVec3d& vecZ)
{
	vecX = GeVec3d::createByStartEndNormalize(ptStart, ptEnd);
	vecZ = GeVec3d::create(0, 0, 1);
	vecY = vecZ ^ vecX;

	// 当路径接近全局 Z 轴时，global Z 与路径平行，叉乘会退化，所以换一个参考方向。
	if (vecY.normalize() < 1.0e-6)
	{
		vecZ = GeVec3d::create(0, 1, 0);
		vecY = vecZ ^ vecX;
		vecY.normalize();
	}

	vecZ = vecX ^ vecY;
	vecZ.normalize();
}

static bool IsArcMiddlePoint(GePoint3d const& ptMiddleLocal)
{
	return sqrt(ptMiddleLocal.y * ptMiddleLocal.y + ptMiddleLocal.z * ptMiddleLocal.z) > 1.0e-6;
}

// 根据本地起点、中点、终点创建路径曲线。中点不偏离弦时使用直线，偏离时使用三点圆弧。
static IGeCurveBasePtr CreateSweepPathCurve(double chordLength, GePoint3d const& ptMiddleLocal)
{
	GePoint3d ptStart = GePoint3d::create(0, 0, 0);
	GePoint3d ptEnd = GePoint3d::create(chordLength, 0, 0);
	if (!IsArcMiddlePoint(ptMiddleLocal))
		return IGeCurveBase::createSegment(GeSegment3d::create(ptStart, ptEnd));

	GeEllipse3d arc = GeEllipse3d::createByPointsOnEllipse(ptStart, ptMiddleLocal, ptEnd);
	return IGeCurveBase::createEllipse(arc);
}

// 把圆弧离散成多段短圆柱并合并到同一个 BPGraphics。
static bool AddArcPipeSegments(
	BPModelR model,
	BPGraphicsR targetGraphic,
	GeEllipse3d const& arc,
	double sectionRadius)
{
	double sweepAngle = fabs(arc.sweep);
	if (sweepAngle < 1.0e-6 || sectionRadius < 1.0e-6)
		return false;

	// 每段圆心角不超过约 3 度。较小的弯曲仍至少使用 24 段，
	// 既让外观足够圆滑，也避免动态拖动时一次生成过多实体。
	int pathSegmentCount = max(24, min(180, (int)ceil(sweepAngle / (PI / 60.0))));
	int createdSegmentCount = 0;

	for (int pathIndex = 0; pathIndex < pathSegmentCount; ++pathIndex)
	{
		double startFraction = (double)pathIndex / (double)pathSegmentCount;
		double endFraction = (double)(pathIndex + 1) / (double)pathSegmentCount;

		GePoint3d segmentStart;
		GePoint3d segmentEnd;
		GeVec3d centerDirection;
		GeVec3d tangent;
		arc.getPointByProportPara(segmentStart, centerDirection, tangent, startFraction);
		arc.getPointByProportPara(segmentEnd, centerDirection, tangent, endFraction);

		double segmentLength = segmentStart.distance(segmentEnd);
		if (segmentLength < 1.0e-6)
			continue;

		// 每个短圆柱先在自己的局部坐标中沿 X 轴创建。
		GeEllipse3d circle = GeEllipse3d::createByCircle(
			GePoint3d::create(0, 0, 0),
			GeVec3d::create(1, 0, 0),
			sectionRadius);
		IGeCurveBasePtr ptrCircle = IGeCurveBase::createEllipse(circle);
		if (ptrCircle.isNull())
			continue;

		GeCurveArrayPtr ptrProfile = GeCurveArray::create(
			ptrCircle,
			GeCurveArray::BOUNDARY_TYPE_Outer);
		if (!ptrProfile.isValid())
			continue;

		GeExtrusionInfo extrusionInfo(
			ptrProfile,
			GeVec3d::create(segmentLength, 0, 0),
			true);
		IGeSolidBasePtr ptrSegmentSolid = IGeSolidBase::createGeExtrusion(extrusionInfo);
		if (!ptrSegmentSolid.isValid())
			continue;

		BPGraphicsPtr ptrSegmentGraphic = model.createPhysicalGraphics();
		if (ptrSegmentGraphic.isNull())
			continue;
		ptrSegmentGraphic->addGeSolidBase(*ptrSegmentSolid);

		// 将局部 X 轴对准本段弦线。圆截面绕 X 轴旋转后仍是同一个圆，
		// 所以这里不依赖圆弧位于 XY、XZ 或任意倾斜平面。
		GeVec3d vecX, vecY, vecZ;
		BuildSweepFrame(segmentStart, segmentEnd, vecX, vecY, vecZ);
		GeTransform segmentTransform =
			GeTransform::createByOriginAndVectors(segmentStart, vecX, vecY, vecZ);
		BPGraphicsUtils::transformPhysicalGraphics(*ptrSegmentGraphic, segmentTransform);
		BPGraphicsUtils::copyPhysicalGraphics(targetGraphic, *ptrSegmentGraphic);
		++createdSegmentCount;
	}

	return createdSegmentCount > 0;
}

// 取得路径起点处的局部切向和一个位于法截面内的半径方向。
// 对圆弧而言，切向沿圆弧前进方向，半径方向取圆弧所在平面的法向。
static void GetStartSectionDirections(
	double chordLength,
	GePoint3d const& ptMiddleLocal,
	GeVec3d& pathTangent,
	GeVec3d& sectionRadiusDirection)
{
	if (!IsArcMiddlePoint(ptMiddleLocal))
	{
		pathTangent = GeVec3d::create(1, 0, 0);
		sectionRadiusDirection = GeVec3d::create(0, 1, 0);
		return;
	}

	GeEllipse3d arc = GeEllipse3d::createByPointsOnEllipse(
		GePoint3d::create(0, 0, 0),
		ptMiddleLocal,
		GePoint3d::create(chordLength, 0, 0));

	GePoint3d ptOnArc;
	GeVec3d centerDirection;
	GeVec3d positiveTangent;
	arc.getPointByProportPara(ptOnArc, centerDirection, positiveTangent, 0.0);

	// positiveTangent 是参数角增大方向；实际路径方向还要考虑 sweep 的正负。
	pathTangent = positiveTangent * (arc.sweep >= 0.0 ? 1.0 : -1.0);
	pathTangent.normalize();

	GeVec3d radial = ptOnArc - arc.center;
	sectionRadiusDirection = radial ^ positiveTangent;
	sectionRadiusDirection.normalize();
}

static GeVec3d LocalVectorToWorld(BPPlacementCR placement, GeVec3d const& localVector)
{
	GePoint3d origin;
	GeVec3d axisX, axisY, axisZ;
	placement.toTransform().getOriginAndVectors(origin, axisX, axisY, axisZ);
	return axisX * localVector.x + axisY * localVector.y + axisZ * localVector.z;
}

SweepDemo::SweepDemo()
{
	// 默认值用于新建对象和动态预览；后续会被布置工具或属性面板覆盖。
	m_objectName = L"SweepDemo";
	m_chordLength = 3000.0;
	m_length = 3000.0;
	m_middlePointLocal = GePoint3d::create(1500.0, 0, 0);
	m_sectionRadius = 300.0;
	m_colorRed = 255;
	m_colorGreen = 140;
	m_colorBlue = 0;
	m_lineWeight = 5;
	m_showPath = true;
}

SweepDemo::~SweepDemo()
{
}

CString SweepDemo::getObjectName() const
{
	return m_objectName;
}

void SweepDemo::setObjectName(CString const& objectName)
{
	// 名称为空时给一个默认值，避免结构树或属性面板显示空白。
	m_objectName = objectName.IsEmpty() ? L"SweepDemo" : objectName;
}

double SweepDemo::getLength() const
{
	return m_length;
}

void SweepDemo::setLength(double length)
{
	// Length 在属性面板中为只读值；保留此接口用于把路径重置为指定长度的直线。
	m_chordLength = max(1.0, length);
	m_length = m_chordLength;
	m_middlePointLocal = GePoint3d::create(m_chordLength / 2.0, 0, 0);
}

double SweepDemo::getSectionRadius() const
{
	return m_sectionRadius;
}

void SweepDemo::setSectionRadius(double sectionRadius)
{
	// 圆形截面半径至少保留 1，避免生成退化圆。
	m_sectionRadius = max(1.0, sectionRadius);
}

int SweepDemo::getColorRed() const
{
	return m_colorRed;
}

void SweepDemo::setColorRed(int colorRed)
{
	m_colorRed = ClampIntValue(colorRed, 0, 255);
}

int SweepDemo::getColorGreen() const
{
	return m_colorGreen;
}

void SweepDemo::setColorGreen(int colorGreen)
{
	m_colorGreen = ClampIntValue(colorGreen, 0, 255);
}

int SweepDemo::getColorBlue() const
{
	return m_colorBlue;
}

void SweepDemo::setColorBlue(int colorBlue)
{
	m_colorBlue = ClampIntValue(colorBlue, 0, 255);
}

int SweepDemo::getLineWeight() const
{
	return m_lineWeight;
}

void SweepDemo::setLineWeight(int lineWeight)
{
	m_lineWeight = max(0, lineWeight);
}

bool SweepDemo::getShowPath() const
{
	return m_showPath;
}

void SweepDemo::setShowPath(bool showPath)
{
	m_showPath = showPath;
}

void SweepDemo::setPathByPoints(GePoint3d const& ptStart, GePoint3d const& ptEnd)
{
	double length = ptStart.distance(ptEnd);
	if (length < 1.0)
		return;

	GeVec3d vecX, vecY, vecZ;
	BuildSweepFrame(ptStart, ptEnd, vecX, vecY, vecZ);

	// 放置矩阵只记录对象“在哪里”和“朝哪里”；
	// 实际几何在本地坐标中沿 X 轴从 0 画到 length。
	GeTransform trans = GeTransform::createByOriginAndVectors(ptStart, vecX, vecY, vecZ);
	BPPlacement placement;
	placement.fromTransform(trans);
	setPlacement(placement);
	m_chordLength = length;
	m_length = length;
	m_middlePointLocal = GePoint3d::create(length / 2.0, 0, 0);
}

void SweepDemo::setPathByThreePoints(GePoint3d const& ptStart, GePoint3d const& ptMiddle, GePoint3d const& ptEnd)
{
	if (ptStart.distance(ptEnd) < 1.0)
		return;

	setPathByPoints(ptStart, ptEnd);
	setMiddlePoint(ptMiddle);
}

void SweepDemo::setMiddlePoint(GePoint3d const& ptMiddle)
{
	if (m_chordLength < 1.0)
		return;

	GeTransform trans = getPlacement().toTransform();
	GePoint3d ptOrigin;
	GeVec3d vecX, vecY, vecZ;
	trans.getOriginAndVectors(ptOrigin, vecX, vecY, vecZ);
	vecX.normalize();
	vecY.normalize();
	vecZ.normalize();

	GePoint3d ptChordMiddle = __localToWorld(GePoint3d::create(m_chordLength / 2.0, 0, 0));
	GeVec3d vecOffset = ptMiddle - ptChordMiddle;

	// 只保留局部 Y/Z 分量，局部 X 分量无论鼠标移动多少都不会改变路径中点。
	double offsetY = vecOffset * vecY;
	double offsetZ = vecOffset * vecZ;
	m_middlePointLocal = GePoint3d::create(m_chordLength / 2.0, offsetY, offsetZ);

	if (IsArcMiddlePoint(m_middlePointLocal))
	{
		GeEllipse3d arc = GeEllipse3d::createByPointsOnEllipse(
			GePoint3d::create(0, 0, 0),
			m_middlePointLocal,
			GePoint3d::create(m_chordLength, 0, 0));
		m_length = arc.getLength();
	}
	else
	{
		m_middlePointLocal = GePoint3d::create(m_chordLength / 2.0, 0, 0);
		m_length = m_chordLength;
	}
}

bool SweepDemo::isArcPath() const
{
	return IsArcMiddlePoint(m_middlePointLocal);
}

GePoint3d SweepDemo::__localToWorld(GePoint3d const& localPt) const
{
	GePoint3d ptWorld = localPt;
	GeTransform trans = getPlacement().toTransform();
	trans.multiply(ptWorld);
	return ptWorld;
}

GePoint3d SweepDemo::getStartPoint() const
{
	return getPlacement().getOrigin();
}

GePoint3d SweepDemo::getEndPoint() const
{
	// 终点由弦长确定；圆弧路径长度通常会大于弦长。
	return __localToWorld(GePoint3d::create(m_chordLength, 0, 0));
}

GePoint3d SweepDemo::getMiddlePoint() const
{
	return __localToWorld(m_middlePointLocal);
}

GeVec3d SweepDemo::getStartTangent() const
{
	GeVec3d tangentLocal;
	GeVec3d radiusDirectionLocal;
	GetStartSectionDirections(m_chordLength, m_middlePointLocal, tangentLocal, radiusDirectionLocal);

	GeVec3d tangentWorld = LocalVectorToWorld(getPlacement(), tangentLocal);
	tangentWorld.normalize();
	return tangentWorld;
}

GePoint3d SweepDemo::getRadiusGripPoint() const
{
	GeVec3d tangentLocal;
	GeVec3d radiusDirectionLocal;
	GetStartSectionDirections(m_chordLength, m_middlePointLocal, tangentLocal, radiusDirectionLocal);

	GeVec3d radiusDirectionWorld = LocalVectorToWorld(getPlacement(), radiusDirectionLocal);
	radiusDirectionWorld.normalize();
	return getStartPoint() + radiusDirectionWorld * getSectionRadius();
}

::p3d::P3DStatus SweepDemo::_copyToData(BIMBase::Core::BPDataR instance, BIMBase::Core::BPProject& project) const
{
	if (T_Super::_copyToData(instance, project) != P3DStatus::SUCCESS)
		return ERROR;

	// 这里把当前对象状态写入 BPData。平台保存、复制、结构树刷新等流程都会依赖这些数据。
	P3DStatus status = instance.setValue(Property_ObjectName, BPValue(getObjectName()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_StartPoint, BPValue(getStartPoint()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_MiddlePoint, BPValue(getMiddlePoint()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_EndPoint, BPValue(getEndPoint()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_Length, BPValue(getLength()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_SectionRadius, BPValue(getSectionRadius()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ColorRed, BPValue(getColorRed()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ColorGreen, BPValue(getColorGreen()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ColorBlue, BPValue(getColorBlue()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_LineWeight, BPValue(getLineWeight()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ShowPath, BPValue(getShowPath()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	return SUCCESS;
}

::p3d::P3DStatus SweepDemo::_initFromData(BIMBase::Core::BPDataCR instance)
{
	if (T_Super::_initFromData(instance) != P3DStatus::SUCCESS)
		return ERROR;

	// 这里和 _copyToData 成对出现：字段名、字段类型、读取顺序都要保持清楚。
	BPValue value;
	P3DStatus status;

	status = instance.getValue(value, Property_ObjectName);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setObjectName(value.getWString().c_str());

	GePoint3d ptStart = getStartPoint();
	GePoint3d ptMiddle = getMiddlePoint();
	GePoint3d ptEnd = getEndPoint();

	status = instance.getValue(value, Property_StartPoint);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	ptStart = value.getPoint3D();

	bool hasMiddlePoint = instance.getValue(value, Property_MiddlePoint) == P3DStatus::SUCCESS;
	if (hasMiddlePoint)
		ptMiddle = value.getPoint3D();

	status = instance.getValue(value, Property_EndPoint);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	ptEnd = value.getPoint3D();

	status = instance.getValue(value, Property_Length);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	double savedLength = value.getDouble();

	// 老版本数据没有 MiddlePoint，Schema 新增字段后的默认值也可能是 (0,0,0)。
	// 老对象保存的 Length 等于起终点弦长，可据此把它安全地迁移为直线路径。
	double chordLength = ptStart.distance(ptEnd);
	GePoint3d ptChordMiddle = GePoint3d::create(
		(ptStart.x + ptEnd.x) / 2.0,
		(ptStart.y + ptEnd.y) / 2.0,
		(ptStart.z + ptEnd.z) / 2.0);
	if (!hasMiddlePoint ||
		(fabs(savedLength - chordLength) < 1.0e-6 && ptMiddle.distance(ptChordMiddle) > 1.0e-6))
	{
		ptMiddle = ptChordMiddle;
	}

	// 三个世界坐标点共同恢复直线或圆弧路径，真实路径长度由几何重新计算。
	setPathByThreePoints(ptStart, ptMiddle, ptEnd);

	status = instance.getValue(value, Property_SectionRadius);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setSectionRadius(value.getDouble());

	status = instance.getValue(value, Property_ColorRed);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setColorRed(value.getInteger());

	status = instance.getValue(value, Property_ColorGreen);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setColorGreen(value.getInteger());

	status = instance.getValue(value, Property_ColorBlue);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setColorBlue(value.getInteger());

	status = instance.getValue(value, Property_LineWeight);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setLineWeight(value.getInteger());

	status = instance.getValue(value, Property_ShowPath);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setShowPath(value.getBoolean());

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

	double chordLength = ClampDoubleValue(m_chordLength, 1.0, 1.0e8);
	double sectionRadius = ClampDoubleValue(getSectionRadius(), 1.0, 1.0e8);

	// 路径中点与弦共线时创建直线，否则由起点、中点、终点创建圆弧。
	IGeCurveBasePtr ptrPathCurve = CreateSweepPathCurve(chordLength, m_middlePointLocal);
	if (ptrPathCurve.isNull())
		return nullptr;

	IGeSolidBasePtr ptrSweepSolid;
	bool hasArcSegments = false;
	if (isArcPath())
	{
		// 圆弧实体采用分段圆柱
		// 三点圆弧仍由现有 StartPoint/MiddlePoint/EndPoint 决定，不增加 Schema 字段。
		GeEllipse3d arc = GeEllipse3d::createByPointsOnEllipse(
			GePoint3d::create(0, 0, 0),
			m_middlePointLocal,
			GePoint3d::create(chordLength, 0, 0));
		hasArcSegments = AddArcPipeSegments(*ptrModel, *ptrGraphic, arc, sectionRadius);
	}
	else
	{
		// 直线路径使用圆截面精确拉伸，得到标准圆柱体。
		GeEllipse3d circle = GeEllipse3d::createByCircle(
			GePoint3d::create(0, 0, 0),
			GeVec3d::create(1, 0, 0),
			sectionRadius);
		IGeCurveBasePtr ptrCircle = IGeCurveBase::createEllipse(circle);
		if (!ptrCircle.isNull())
		{
			GeCurveArrayPtr ptrProfile = GeCurveArray::create(ptrCircle, GeCurveArray::BOUNDARY_TYPE_Outer);
			if (ptrProfile.isValid())
			{
				GeExtrusionInfo extrusionInfo(
					ptrProfile,
					GeVec3d::create(chordLength, 0, 0),
					true);
				ptrSweepSolid = IGeSolidBase::createGeExtrusion(extrusionInfo);
			}
		}
	}

	if (!ptrSweepSolid.isNull())
		ptrGraphic->addGeSolidBase(*ptrSweepSolid);

	if (getShowPath())
	{
		// 可选中心线，方便在模型中看清扫掠路径，也可通过属性面板开关。
		if ((!isArcPath() || hasArcSegments) && !ptrPathCurve.isNull())
			ptrGraphic->addGeCurve(*ptrPathCurve);
	}

	// 颜色和线宽最终作用在生成的 BPGraphics 上，而不是直接作用在业务对象成员上。
	BIMBase::BPColorDef colorDef(getColorRed(), getColorGreen(), getColorBlue());
	UInt32 nColor = BPColorUtil::getEntityColor(colorDef, project, true);
	BPSymbology symbology;
	symbology.color = nColor;
	symbology.weight = (UInt32)getLineWeight();
	symbology.style = 0;
	ptrGraphic->setSymbologySource(BPSymbologySource::enEntity);
	ptrGraphic->setSymbology(symbology);

	return ptrGraphic;
}

BIMBase::BPSnapStatus SweepDemo::_onSnap(BIMBase::Core::BPSnapContext& snapContext)
{
	BPSnapMode snapMode = snapContext.getSnapMode();
	p3d::platform::BPSnapPathImpP pSnapPath = snapContext.getSnapPath();
	if (NULL == pSnapPath)
		return BPSnapStatus::eDisabled;

	if (snapMode == BPSnapMode::MidPoint)
	{
		// 本对象只额外提供中点捕捉，方便用户快速选中路径中心。
		GePoint3d hitPoint = getMiddlePoint();
		snapContext.setSnapInfo(0, snapMode, hitPoint, false, true, 0, NULL);
		return BPSnapStatus::eSuccess;
	}

	return BPSnapStatus::eNotSnappable;
}
