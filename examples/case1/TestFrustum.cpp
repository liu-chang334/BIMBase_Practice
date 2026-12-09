#include "stdafx.h"
#include "TestFrustum.h"



#define Property_BottomLength                       "BottomLength"
#define Property_BottomWidth                        "BottomWidth"

#define Property_TopLength                          "TopLength"
#define Property_TopWidth                           "TopWidth"

#define Property_Height                             "Height"

#define Property_LineWidth                           "LineWidth"

#define Property_ColorR                              "ColorR"
#define Property_ColorG                              "ColorG"
#define Property_ColorB                              "ColorB"




using namespace DemoObject;

TestFrustum::TestFrustum() 
	:m_fBottomLength(100.0), m_fBottomWidth(100.0),
	m_fTopLength(200.0), m_fTopWidth(200.0),
	m_fHeight(150.0), m_nLineWidth(10), 
	m_nColorR(135), m_nColorG(206), m_nColorB(235)
{

}


TestFrustum::~TestFrustum() = default;

GePoint3d TestFrustum::BottomCenterP() const 
{ 
	GePoint3d ptMiddle{ getBottomLength() / 2.0, getBottomWidth()/2.0,0.0 };
	//墙局部坐标系转到世界坐标系下
	GeTransform trans = getPlacement().toTransform();
	trans.multiply(ptMiddle);
	return ptMiddle;
}

GePoint3d TestFrustum::TopCenterP() const
{ 
	GePoint3d ptMiddle{ 0.0, 0.0, getHeight()};
	//墙局部坐标系转到世界坐标系下
	GeTransform trans = getPlacement().toTransform();
	trans.multiply(ptMiddle);
	return ptMiddle;
}


::p3d::P3DStatus TestFrustum::_copyToData(BIMBase::Core::BPDataR instance, BIMBase::Core::BPProject& project) const
{

	if (T_Super::_copyToData(instance, project) != P3DStatus::SUCCESS)
		return ERROR;

	P3DStatus status;
	status = instance.setValue(Property_BottomLength, BPValue(this->getBottomLength()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_BottomWidth, BPValue(this->getBottomWidth()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_TopLength, BPValue(this->getTopLength()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_TopWidth, BPValue(this->getTopWidth()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_Height, BPValue(this->getHeight()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_LineWidth, BPValue(this->getLineWidth()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ColorR, BPValue(this->getColorR()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ColorG, BPValue(this->getColorG()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	status = instance.setValue(Property_ColorB, BPValue(this->getColorB()));
	if (P3DStatus::SUCCESS != status)
		return ERROR;

	return SUCCESS;
}


::p3d::P3DStatus TestFrustum::_initFromData(BIMBase::Core::BPDataCR	instance)
{
	if (T_Super::_initFromData(instance) != P3DStatus::SUCCESS)
		return ERROR;

	BPValue value;
	P3DStatus status;

	status = instance.getValue(value, Property_BottomLength);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setBottomLength(value.getDouble());

	status = instance.getValue(value, Property_BottomWidth);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setBottomWidth(value.getDouble());

	status = instance.getValue(value, Property_TopLength);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setTopLength(value.getDouble());

	status = instance.getValue(value, Property_TopWidth);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setTopWidth(value.getDouble());

	status = instance.getValue(value, Property_Height);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setHeight(value.getDouble());

	status = instance.getValue(value, Property_LineWidth);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setLineWidth(value.getInteger());

	status = instance.getValue(value, Property_ColorR);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setColorR(value.getInteger());


	status = instance.getValue(value, Property_ColorG);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setColorG(value.getInteger());

	status = instance.getValue(value, Property_ColorB);
	if (P3DStatus::SUCCESS != status)
		return ERROR;
	setColorB(value.getInteger());

	return SUCCESS;
}



BIMBase::Core::BPGraphicsPtr TestFrustum::_createPhysicalGraphics(BIMBase::Core::BPProjectR project, BIMBase::PModelIdCR modelId, bool bIsDynamics)
{
	BPModelPtr ptrModel = project.getModelById(modelId);
	if (ptrModel.isNull())
		return nullptr;

	BPGraphicsPtr ptrGraphic = ptrModel->createPhysicalGraphics();
	if (ptrGraphic.isNull())
		return nullptr;

	double fBottomWidth = this->getBottomWidth();
	double fBottomLength = this->getBottomLength();
	double fTopWidth = this->getTopWidth();
	double fTopLength = this->getTopLength();
	double fHeight = this->getHeight();
		
	GeBoxInfo GeBoxFrustum = GeBoxInfo::createByCenter(
		GePoint3d::create(0.0, 0.0, 0.0),
		GePoint3d::create(0.0, 0.0, fHeight),
		GeVec3d::create(1.0, 0.0, 0.0),
		GeVec3d::create(0.0, 1.0, 0.0),
		fBottomLength, fBottomWidth,fTopLength, fTopWidth, True);
	

	IGeSolidBasePtr ptrExtrusion = IGeSolidBase::createGeBox(GeBoxFrustum);
	ptrGraphic->addGeSolidBase(*ptrExtrusion);

	return ptrGraphic;
}

void MakeTestFrustumWch()
{
	using namespace DemoObject;

	BPProjectP pProject = BPApplication::getInstance().getProjectManager()->getMainProject();
	if (pProject == nullptr)
		return;

	::BIMBase::PModelId modelId = pProject->getActiveModel()->getModelId();
	DemoObject::TestFrustumP cube = TestFrustum::create();

	//增加构件到工程中
	if (SUCCESS != cube->addToProject(*pProject, modelId))
	{
		AfxMessageBox(L"Can not add to project!");
	}
}