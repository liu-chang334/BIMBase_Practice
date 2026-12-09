#include "Sweep.h"
#include "P3DGeomObject/GeSweptBodyInfo.h"
#include "BPDataCore/BPEntitySymbologyEvent.h"

namespace course {
namespace {
constexpr std::array<const char *, 3> PathFields{"StartPoint", "MiddlePoint", "EndPoint"};

bool finitePoint(GePoint3dCR p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }

IGeSolidBasePtr extrudeCircle(GePoint3dCR start, GePoint3dCR end, double radius) {
    const GeVec3d axis = end - start;
    GeVec3d tangent = axis;
    tangent.normalize();
    const GeVec3d up = std::abs(tangent.z) < 0.9 ? GeVec3d::create(0, 0, 1) : GeVec3d::create(0, 1, 0);
    GeVec3d u = up ^ tangent;
    u.normalize();
    const GeVec3d v = tangent ^ u;
    const auto ellipse = GeEllipse3d::create(start.x, start.y, start.z, radius * u.x, radius * u.y, radius * u.z, radius * v.x,
                                             radius * v.y, radius * v.z, 0, 6.28318530717958647692);
    const auto section = GeCurveArray::createEllipseCurve(ellipse);
    if (section.isNull())
        return nullptr;
    return IGeSolidBase::createGeExtrusion(GeExtrusionInfo(section, axis, true));
}
}  // namespace

bool Sweep::valid() const {
    return std::all_of(path.begin(), path.end(), finitePoint) && path[0].distance(path[1]) > MinLength &&
           path[1].distance(path[2]) > MinLength && path[0].distance(path[2]) > MinLength && std::isfinite(radius) &&
           radius > MinLength && !title.empty() && title.size() <= 80 && weight >= 0 && weight <= 64 && color <= RGB(255, 255, 255);
}

IGeSolidBasePtr Sweep::createSolid() const {
    if (!valid())
        return nullptr;
    const GeVec3d chord = path[2] - path[0];
    const GeVec3d offset = path[1] - path[0];
    const double chordLength = chord.magnitude();
    const double projection = (offset * chord) / chordLength;
    if ((offset ^ chord).magnitude() / chordLength < MinLength) {
        if (projection <= 0 || projection >= chordLength)
            return nullptr;
        return extrudeCircle(path[0], path[2], radius);
    }
    pvector<GePoint3d> controls;
    for (const auto &point : path)
        controls.push_back(point);
    GeSweptBodyInfo info;
    if (!GeSweptBodyInfo::createBPRoundPipeBsplineLoftByInterpolation(info, controls, radius, 3))
        return nullptr;
    return IGeSolidBase::createGeSweptBody(info);
}

P3DStatus Sweep::_copyToData(BPDataR data, BPProjectR project) const {
    if (!valid() || BPGraphicElement::_copyToData(data, project) != SUCCESS)
        return ERROR;
    for (size_t i = 0; i < path.size(); ++i)
        if (data.setValue(PathFields[i], BPValue(path[i])) != SUCCESS)
            return ERROR;
    return data.setValue("SectionRadius", BPValue(radius)) == SUCCESS &&
                   data.setValue("SweepTitle", BPValue(title.c_str())) == SUCCESS &&
                   data.setValue("RgbColor", BPValue(static_cast<int>(color))) == SUCCESS &&
                   data.setValue("LineWeight", BPValue(weight)) == SUCCESS
               ? SUCCESS
               : ERROR;
}

P3DStatus Sweep::_initFromData(BPDataCR data) {
    if (BPGraphicElement::_initFromData(data) != SUCCESS)
        return ERROR;
    BPValue value;
    for (size_t i = 0; i < path.size(); ++i) {
        if (data.getValue(value, PathFields[i]) != SUCCESS || !value.isPoint3D())
            return ERROR;
        path[i] = value.getPoint3D();
    }
    if (data.getValue(value, "SectionRadius") != SUCCESS || !value.isDouble())
        return ERROR;
    radius = value.getDouble();
    if (data.getValue(value, "SweepTitle") != SUCCESS || !value.isString())
        return ERROR;
    title = value.getWString().c_str();
    if (data.getValue(value, "RgbColor") != SUCCESS || !value.isInteger())
        return ERROR;
    color = static_cast<COLORREF>(value.getInteger());
    if (data.getValue(value, "LineWeight") != SUCCESS || !value.isInteger())
        return ERROR;
    weight = value.getInteger();
    return valid() ? SUCCESS : ERROR;
}

BPGraphicsPtr Sweep::_createPhysicalGraphics(BPProjectR project, PModelIdCR model, bool dynamics) {
    auto solid = createSolid();
    auto target = project.getModelById(model);
    if (solid.isNull() || target.isNull())
        return nullptr;
    auto graphics = target->createPhysicalGraphics();
    if (graphics.isNull())
        return nullptr;
    BPColorDef rgb(GetRValue(color), GetGValue(color), GetBValue(color));
    auto style = graphics->getSymbology();
    style.color = BPColorUtil::getEntityColor(rgb, project, !dynamics);
    style.weight = static_cast<UInt32>(weight);
    graphics->setSymbologySource(BPSymbologySource::enPart);
    if (graphics->addGeSolidBase(*solid, style) != SUCCESS)
        return nullptr;
    return graphics;
}

P3DStatus Sweep::_onTransform(GeTransformCR transform) {
    for (auto &point : path)
        point = GePoint3d::createByTransform(transform, point);
    return valid() ? SUCCESS : ERROR;
}

void Sweep::_getDescription(PStringR description, BPEntityCR) { description = title.c_str(); }

IBPObjectPtr SweepExtension::_getBPObject() { return new Sweep(); }

IBPObjectPtr SweepExtension::_getBPObject(BPDataCR data) {
    IBPObjectPtr result = new Sweep();
    return result->initFromData(data) == SUCCESS ? result : IBPObjectPtr();
}

bool loadSweep(Sweep &sweep, BPEntityCR entity) {
    const auto data = BPDataUtil::getDataOnEntity(entity);
    return data.isValid() && loadSweep(sweep, *data);
}

bool loadSweep(Sweep &sweep, BPDataCR data) {
    return data.getSchemaName() == SchemaName && data.getClassName() == ClassName && sweep.initFromData(data) == SUCCESS;
}

bool addSweep(Sweep &sweep, BPProjectR project, PModelIdCR model) {
    return sweep.createSolid().isValid() && sweep.addToProject(project, model) == SUCCESS;
}

bool updateSweep(Sweep &sweep, BPProjectR project) {
    return sweep.createSolid().isValid() && sweep.replaceInProject(project) == SUCCESS;
}

void report(const wchar_t *message) { AfxMessageBox(message, MB_OK | MB_ICONINFORMATION); }
}  // namespace course
