#include "Edit.h"
#include "Sweep.h"
#include "BPDataCore/BPPointDragManipulator.h"
#include "BPDataCore/BPManipulatorManager.h"

namespace course {
namespace {
enum Property { Title, Radius, Weight, Color, StartX };
constexpr const wchar_t *Coordinates[] = {L"起点 X",   L"起点 Y", L"起点 Z", L"中间点 X", L"中间点 Y",
                                          L"中间点 Z", L"终点 X", L"终点 Y", L"终点 Z"};

double &coordinate(Sweep &sweep, int index) {
    auto &point = sweep.path[index / 3];
    const std::array<double *, 3> values{&point.x, &point.y, &point.z};
    return *values[index % 3];
}

BPProjectP projectFor(const BPEntity &entity) { return entity.getBPProject(); }
BPProjectP projectFor(const BPData &data) { return data.getProject(); }

template <class Value, class Getter>
void appendProperty(PBBimUIProperyList &list, int index, const wchar_t *label, Value value, Getter differs) {
    PBBimUIPropertyItem item(label, value);
    item.setMultiValue(differs());
    list.Append(index, item);
}

template <class Selection> void readProperties(const Selection &selected, PBBimUIProperyList &list) {
    std::vector<std::unique_ptr<Sweep>> sweeps;
    for (const auto &entry : selected) {
        auto sweep = std::make_unique<Sweep>();
        if (entry && loadSweep(*sweep, *entry))
            sweeps.push_back(std::move(sweep));
    }
    if (sweeps.empty())
        return;

    auto different = [&](auto field) {
        return std::any_of(sweeps.begin() + 1, sweeps.end(),
                           [&](const auto &sweep) { return sweeps.front().get()->*field != sweep.get()->*field; });
    };
    auto &first = *sweeps.front();
    list.AppendGroup(L"扫掠体属性");
    appendProperty(list, Title, L"构件名称", first.title.c_str(), [&] { return different(&Sweep::title); });
    appendProperty(list, Radius, L"截面半径", first.radius, [&] { return different(&Sweep::radius); });
    appendProperty(list, Weight, L"线宽", first.weight, [&] { return different(&Sweep::weight); });
    appendProperty(list, Color, L"显示颜色", first.color, [&] { return different(&Sweep::color); });
    for (int i = 0; i < static_cast<int>(std::size(Coordinates)); ++i) {
        const double value = coordinate(first, i);
        appendProperty(list, StartX + i, Coordinates[i], value, [&] {
            return std::any_of(sweeps.begin() + 1, sweeps.end(), [&](const auto &sweep) { return coordinate(*sweep, i) != value; });
        });
    }
}

bool changeProperty(Sweep &sweep, int index, const PBBimUIPropertyItem &item) {
    switch (index) {
    case Title:
        return item.getValue(sweep.title);
    case Radius:
        return item.getValue(sweep.radius);
    case Weight:
        return item.getValue(sweep.weight);
    case Color:
        return item.getValue(sweep.color);
    default:
        return index >= StartX && index < StartX + static_cast<int>(std::size(Coordinates)) &&
               item.getValue(coordinate(sweep, index - StartX));
    }
}

template <class Selection> TIErrorStatus writeProperties(const Selection &selected, int index, const PBBimUIPropertyItem &item) {
    std::vector<std::pair<BPProjectP, std::unique_ptr<Sweep>>> updates;
    for (const auto &entry : selected) {
        if (!entry)
            continue;
        auto sweep = std::make_unique<Sweep>();
        BPProjectP project = projectFor(*entry);
        if (!project || !loadSweep(*sweep, *entry))
            continue;
        if (!changeProperty(*sweep, index, item) || sweep->createSolid().isNull()) {
            report(L"属性值或扫掠几何无效，请检查名称、半径、线宽或路径点。");
            return TIErrorStatus::failed;
        }
        updates.emplace_back(project, std::move(sweep));
    }
    if (updates.empty())
        return TIErrorStatus::failed;
    for (const auto &update : updates) {
        if (update.second->replaceInProject(*update.first) != SUCCESS)
            return TIErrorStatus::failed;
    }
    return TIErrorStatus::succeed;
}

class SweepProperty final : public IToolProperty {
    void OnPropertyGet(const std::vector<BPEntityP> &entries, PBBimUIProperyList &list) override { readProperties(entries, list); }
    TIErrorStatus OnPropertySet(const std::vector<BPEntityP> &entries, int index, const PBBimUIPropertyItem &item) override {
        return writeProperties(entries, index, item);
    }
    void OnDataPropertyGet(const std::vector<BPDataPtr> &entries, PBBimUIProperyList &list) override { readProperties(entries, list); }
    TIErrorStatus OnDataPropertySet(const std::vector<BPDataPtr> &entries, int index, const PBBimUIPropertyItem &item) override {
        return writeProperties(entries, index, item);
    }
};

class SweepGrips final : public BPPointDragManipulator {
    bool _onCreateControls(BPEntityCR entity) override {
        Sweep sweep;
        if (!loadSweep(sweep, entity))
            return false;
        for (const auto &point : sweep.path)
            addControlPoint(point);
        return true;
    }

    StatusInt _doDragControls(BPEntityR entity, BPBaseButtonEventCR event, bool dynamics) override {
        Sweep sweep;
        auto *project = entity.getBPProject();
        if (!project || !event.getPoint() || !loadSweep(sweep, entity))
            return ERROR;
        const auto &controls = m_controls.m_locations;
        const auto active = std::find_if(controls.begin(), controls.end(),
                                         [](const auto *grip) { return grip && grip->m_state == CONTROL_STATE_Flashed; });
        const auto index = static_cast<size_t>(std::distance(controls.begin(), active));
        if (index >= sweep.path.size())
            return ERROR;
        _getAdjustedPoint(sweep.path[index], event);
        if (dynamics) {
            auto graphics = sweep.createPhysicalGraphics(*project, entity.getEntityId().m_modelId, true);
            if (graphics.isNull())
                return ERROR;
            graphics->finish();
            entity = graphics->getEntityR();
            return SUCCESS;
        }
        if (!updateSweep(sweep, *project))
            return ERROR;
        (*active)->m_point = sweep.path[index];
        return SUCCESS;
    }
};

class GripExtension final : public IBPDragManipulatorExtension {
    BPIDragManipulatorP _getIDragManipulator(BPEntityCR, BPPickDataCP) override { return new SweepGrips(); }
};

template <class Action> void forSweeps(const std::vector<BPEntityPtr> &entities, Action action) {
    for (const auto &entity : entities) {
        Sweep sweep;
        if (entity.isValid() && entity->getBPProject() && loadSweep(sweep, *entity))
            action(sweep, *entity->getBPProject(), entity->getEntityId().m_modelId);
    }
}

void previewTransform(const std::vector<BPEntityPtr> &entities, GeTransformCR transform, BPRedrawEntitys &redraw) {
    forSweeps(entities, [&](Sweep &sweep, BPProjectR project, PModelIdCR model) {
        if (sweep.onTransform(transform) != SUCCESS)
            return;
        auto graphics = sweep.createPhysicalGraphics(project, model, true);
        if (graphics.isValid()) {
            graphics->finish();
            redraw.doRedraw(graphics->getEntityR());
        }
    });
}

class SweepMove final : public IToolMove {
    void ElementsSelected(std::vector<BPEntityPtr> &) override {}
    void Dynamic(const std::vector<BPEntityPtr> &entities, GeTransformCR transform, BPRedrawEntitys &redraw) override {
        previewTransform(entities, transform, redraw);
    }
    void Move(const std::vector<BPEntityPtr> &entities, GeTransformCR transform) override {
        forSweeps(entities, [&](Sweep &sweep, BPProjectR project, PModelIdCR) {
            if (sweep.onTransform(transform) == SUCCESS)
                updateSweep(sweep, project);
        });
    }
};

class SweepCopy final : public IToolCopy {
    void ElementsSelected(std::vector<BPEntityPtr> &) override {}
    void Dynamic(const std::vector<BPEntityPtr> &entities, GeTransformCR transform, BPRedrawEntitys &redraw) override {
        previewTransform(entities, transform, redraw);
    }
    void Copy(const std::vector<BPEntityPtr> &entities, GeTransformCR transform, unsigned count) override {
        forSweeps(entities, [&](Sweep &original, BPProjectR project, PModelIdCR model) {
            Sweep copy;
            copy.title = original.title;
            copy.path = original.path;
            copy.radius = original.radius;
            copy.weight = original.weight;
            copy.color = original.color;
            for (unsigned i = 0; i < count; ++i) {
                if (copy.onTransform(transform) != SUCCESS || !addSweep(copy, project, model))
                    break;
                copy.setDataKey(BPDataKey());
            }
        });
    }
};

class SweepDelete final : public IToolDelete {
    void ElementsSelected(std::vector<BPEntityPtr> &) override {}
    TIErrorStatus Delete(const std::vector<BPEntityPtr> &entities) override {
        bool removed = false;
        bool failed = false;
        forSweeps(entities, [&](Sweep &sweep, BPProjectR project, PModelIdCR) {
            if (sweep.deleteFromProject(project) == SUCCESS)
                removed = true;
            else
                failed = true;
        });
        return removed && !failed ? TIErrorStatus::succeed : TIErrorStatus::failed;
    }
};

template <class Tool> class Factory final : public IToolInterfaceFactory {
    IToolInterface *CreateInterface() override {
        auto *instance = new Tool();
        instance->AddRef();
        return instance;
    }
};
Factory<SweepProperty> propertyFactory;
Factory<SweepMove> moveFactory;
Factory<SweepCopy> copyFactory;
Factory<SweepDelete> deleteFactory;
}  // namespace

void registerEditors() {
    PBBimToolsInterfaceManager::RegisterFactory(ClassName, IToolNameProperty, &propertyFactory);
    PBBimToolsInterfaceManager::RegisterFactory(ClassName, IToolNameMove, &moveFactory);
    PBBimToolsInterfaceManager::RegisterFactory(ClassName, IToolNameCopy, &copyFactory);
    PBBimToolsInterfaceManager::RegisterFactory(ClassName, IToolNameDelete, &deleteFactory);
    BPManipulatorExtensionManager::registerDragManipulatorExtension(L"SweepCourse:CourseSweep", new GripExtension());
}
}  // namespace course
