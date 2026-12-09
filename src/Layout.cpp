#include "Sweep.h"
#include <filesystem>
#include <sstream>

namespace course
{
namespace
{
enum class LayoutMode { Path, Section };

std::optional<LayoutMode> chooseLayout()
{
    static int moduleMarker = 0;
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&moduleMarker), &module))
        return std::nullopt;
    std::wstring modulePath(32768, L'\0');
    const DWORD count = GetModuleFileNameW(module, modulePath.data(), static_cast<DWORD>(modulePath.size()));
    if (count == 0 || count >= modulePath.size())
        return std::nullopt;
    modulePath.resize(count);
    const auto chooser = std::filesystem::path(modulePath).parent_path() / L"SweepLayoutChooser.exe";
    const auto folder = chooser.parent_path().wstring();
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(chooser.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr,
        folder.c_str(), &startup, &process))
    {
        report(L"无法启动 Qt 布置弹窗。请保留完整的插件构建目录。");
        return std::nullopt;
    }
    const HWND owner = GetActiveWindow();
    const bool disableOwner = owner && IsWindowEnabled(owner);
    if (disableOwner)
        EnableWindow(owner, FALSE);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD status = 0;
    GetExitCodeProcess(process.hProcess, &status);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (disableOwner)
    {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    if (status == 10)
        return LayoutMode::Path;
    if (status == 11)
        return LayoutMode::Section;
    if (status != 0)
        report(L"Qt 布置弹窗退出异常。请检查 Qt 运行库。");
    return std::nullopt;
}

struct WorkPlane
{
    GePoint3d origin = GePoint3d::createByZero();
    GeVec3d normal = GeVec3d::create(0, 0, 1);

    static WorkPlane current()
    {
        WorkPlane plane;
        GeRotMatrix rotation = GeRotMatrix::createIdentityMatrix();
        BPTempUcsMngr::getOrigin(plane.origin);
        BPTempUcsMngr::getRotation(rotation);
        GeVec3d x, y;
        rotation.getRows(x, y, plane.normal);
        plane.normal.normalize();
        return plane;
    }

    GePoint3d project(GePoint3dCR point) const
    {
        const double distance = (point - origin) * normal;
        return point - normal * distance;
    }
};

class LayoutTool final : public BPPrimitiveTool
{
public:
    explicit LayoutTool(LayoutMode mode) : mode_(mode) {}

private:
    Utf8CP _getToolName() const override { return "sweepCourseLayout"; }

    void _onPostInstall() override
    {
        BPPrimitiveTool::_onPostInstall();
        auto& snap = BPSnap::getInstance();
        previousSnap_ = snap.isSnapEnabled();
        previousTracer_ = Tracer::TracerProxy::GetTracerType();
        snap.enableSnap(true);
        Tracer::TracerProxy::SetTracerType(Tracer::eTracerType::NORMAL);
        showInputDlg(true);
        ownsUcs_ = mode_ == LayoutMode::Section && !BPTempUcsMngr::isActive();
        if (ownsUcs_)
            BPTempUcsMngr::activate();
        prompt();
    }

    void _onCleanup() override
    {
        if (ownsUcs_)
            BPTempUcsMngr::deactivate();
        showInputDlg(false);
        Tracer::TracerProxy::SetTracerType(previousTracer_);
        BPSnap::getInstance().enableSnap(previousSnap_);
        BPPrimitiveTool::_onCleanup();
    }

    void _onRestartTool() override { (new LayoutTool(mode_))->installTool(); }

    bool _onDataButton(BPBaseButtonEventCP event) override
    {
        if (!event || !event->getPoint())
            return false;
        return acceptPoint(*event->getPoint(), event->getViewport());
    }

    bool _onResetButton(BPBaseButtonEventCP) override
    {
        if (mode_ == LayoutMode::Path && points_.size() == 2)
        {
            Sweep sweep;
            setStraightPath(sweep, points_[0], points_[1]);
            if (commit(sweep))
                reset();
            else
            {
                points_.pop_back();
                setToolPrompt(L"直线扫掠生成失败，请重选第二点。");
            }
            return true;
        }
        _exitTool();
        return true;
    }

    void _onUserInput(const wchar_t* text, BPBaseButtonEventCP event) override
    {
        if (!text)
            return;
        std::wstring coordinates(text);
        std::replace(coordinates.begin(), coordinates.end(), L'，', L',');
        std::replace(coordinates.begin(), coordinates.end(), L',', L' ');
        std::wistringstream input(coordinates);
        input.imbue(std::locale::classic());
        GePoint3d point;
        wchar_t extra;
        if ((input >> point.x >> point.y >> point.z) && !(input >> extra))
        {
            auto* view = event ? event->getViewport() : BPViewManager::getInstance().getActivedViewport();
            acceptPoint(point, view);
        }
        else
            BPPrimitiveTool::_onUserInput(text, event);
    }

    bool _onModelMotion(BPBaseButtonEventCP) override
    {
        if (!getDynamicsStarted())
            _beginDynamics();
        return true;
    }

    void _onDynamicFrame(BPBaseButtonEventCP event) override
    {
        if (points_.empty() || !event || !event->getPoint() || !event->getViewport())
            return;
        auto* model = event->getViewport()->getTargetModel();
        if (!matches(model))
            return;
        Sweep sweep;
        complete(sweep, *event->getPoint());
        auto graphics = sweep.createPhysicalGraphics(*model->getBPProject(), modelId_, true);
        if (graphics.isNull())
            return;
        graphics->finish();
        BPRedrawEntitys redraw;
        redraw.setDrawMode(BPDrawMode::enTempDraw);
        redraw.setDrawPurpose(BPDrawPurpose::enDynamics);
        redraw.setDynamicsViews(event->getViewport());
        redraw.doRedraw(graphics->getEntityR());
    }

    static void setStraightPath(Sweep& sweep, GePoint3dCR start, GePoint3dCR end)
    {
        sweep.path = {start, start + (end - start) * 0.5, end};
    }

    void complete(Sweep& sweep, GePoint3dCR point) const
    {
        if (mode_ == LayoutMode::Section)
        {
            sweep.radius = points_.front().distance(plane_.project(point));
            setStraightPath(sweep, points_.front(), points_.front() + plane_.normal * 3000);
        }
        else if (points_.size() == 1)
            setStraightPath(sweep, points_[0], point);
        else
            sweep.path = {points_[0], points_[1], point};
    }

    bool matches(BPModelP model) const
    {
        return model && model->getBPProject() == project_ && model->getModelId() == modelId_;
    }

    bool commit(Sweep& sweep)
    {
        return project_ && addSweep(sweep, *project_, modelId_);
    }

    bool acceptPoint(GePoint3dCR point, BPViewportP view)
    {
        auto* model = view ? view->getTargetModel() : nullptr;
        if (!model || !std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
            return false;
        if (points_.empty())
        {
            project_ = model->getBPProject();
            modelId_ = model->getModelId();
            if (mode_ == LayoutMode::Section)
                plane_ = WorkPlane::current();
        }
        else if (!matches(model))
        {
            setToolPrompt(L"请继续在起点所在的模型中取点。");
            return false;
        }
        const auto candidate = mode_ == LayoutMode::Section ? plane_.project(point) : point;
        if (!points_.empty() && points_.back().distance(candidate) <= MinLength)
        {
            setToolPrompt(L"点位重合，请重新取点。");
            return false;
        }
        if (points_.empty() || (mode_ == LayoutMode::Path && points_.size() == 1))
        {
            points_.push_back(candidate);
            prompt();
            return true;
        }
        Sweep sweep;
        complete(sweep, candidate);
        if (!commit(sweep))
        {
            setToolPrompt(L"生成扫掠体失败，请调整点位，或检查工程是否加载了扫掠体 Schema。");
            return false;
        }
        reset();
        return true;
    }

    void reset()
    {
        points_.clear();
        project_ = nullptr;
        prompt();
    }

    void prompt()
    {
        if (mode_ == LayoutMode::Section)
            setToolPrompt(points_.empty() ? L"在工作平面上指定截面中心" : L"在同一工作平面上指定圆周点");
        else
        {
            constexpr const wchar_t* prompts[]{L"指定扫掠起点", L"指定路径第二点",
                L"指定路径终点，或右键完成两点直线扫掠"};
            setToolPrompt(prompts[points_.size()]);
        }
    }

    LayoutMode mode_;
    std::vector<GePoint3d> points_;
    WorkPlane plane_;
    BPProjectP project_ = nullptr;
    PModelId modelId_;
    bool ownsUcs_ = false;
    bool previousSnap_ = false;
    Tracer::eTracerType previousTracer_ = Tracer::eTracerType::NORMAL;
};

void launchChooser()
{
    const auto mode = chooseLayout();
    if (mode)
        (new LayoutTool(*mode))->installTool();
}

void startPath() { (new LayoutTool(LayoutMode::Path))->installTool(); }
void startSection() { (new LayoutTool(LayoutMode::Section))->installTool(); }
}

void registerLayout()
{
    BPToolsManager::registerFun("sweepCourseLayout", &launchChooser);
    BPToolsManager::registerFun("sweepCoursePath", &startPath);
    BPToolsManager::registerFun("sweepCourseSection", &startSection);
}
}
