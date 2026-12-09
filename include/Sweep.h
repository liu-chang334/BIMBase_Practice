#pragma once
#include "Sdk.h"

namespace course
{
inline constexpr auto SchemaName = "SweepCourse";
inline constexpr auto ClassName = "CourseSweep";
inline constexpr auto SchemaNameW = L"SweepCourse";
inline constexpr auto ClassNameW = L"CourseSweep";
inline constexpr double MinLength = 1e-5;

class Sweep final : public BPGraphicElement
{
public:
    std::array<GePoint3d, 3> path{
        GePoint3d::create(0, 0, 0), GePoint3d::create(1500, 0, 0), GePoint3d::create(3000, 0, 0)};
    double radius = 200;
    std::wstring title = L"圆截面扫掠体";
    COLORREF color = RGB(58, 125, 184);
    int weight = 2;

    IGeSolidBasePtr createSolid() const;
    bool valid() const;

protected:
    Utf8String _getSchemaName() const override { return SchemaName; }
    Utf8String _getClassName() const override { return ClassName; }
    P3DStatus _copyToData(BPDataR data, BPProjectR project) const override;
    P3DStatus _initFromData(BPDataCR data) override;
    BPGraphicsPtr _createPhysicalGraphics(BPProjectR project, PModelIdCR model, bool dynamics) override;
    P3DStatus _onTransform(GeTransformCR transform) override;
    void _getDescription(PStringR description, BPEntityCR entity) override;
};

class SweepExtension final : public IBPObjectExtension
{
    IBPObjectPtr _getBPObject() override;
    IBPObjectPtr _getBPObject(BPDataCR data) override;
};

bool loadSweep(Sweep& sweep, BPEntityCR entity);
bool loadSweep(Sweep& sweep, BPDataCR data);
bool addSweep(Sweep& sweep, BPProjectR project, PModelIdCR model);
bool updateSweep(Sweep& sweep, BPProjectR project);
void report(const wchar_t* message);
void registerEditors();
void registerLayout();
void showSweepTree();
}
