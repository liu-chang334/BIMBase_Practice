#include "Plugin.h"
#include "Edit.h"
#include "Layout.h"
#include "Sweep.h"
#include "Tree.h"
#include "PBBimCore/PBBimExtensionModule.h"
#include "BPPluginManager/BPPluginManagerApi.h"

PBBIM_IMPLEMENT_EXTENSION_MODULE(SweepCourseModule)

namespace {
class SweepPlugin final : public BIMBase::Plugin::BPPluginFactory {
    void _initPluginInformation(BIMBase::Plugin::PluginInformation &information) override {
        information.m_wsPluginDescribe = L"扫掠体课程作业";
    }
};
SweepPlugin plugin;
}  // namespace

BOOL APIENTRY DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    auto &manager = BIMBase::Plugin::BPPluginManager::getInstance();
    if (reason == DLL_PROCESS_ATTACH) {
        if (!SweepCourseModule.AttachInstance(instance))
            return FALSE;
        manager.registerPlugin(&plugin);
        BPObjectExtensionManager::getInstance().registerBPObjectExtension(course::SchemaName, course::ClassName,
                                                                          new course::SweepExtension());
        course::registerEditors();
        course::registerLayout();
        BPToolsManager::registerFun("sweepCourseTree", &course::showSweepTree);
    } else if (reason == DLL_PROCESS_DETACH) {
        manager.unRegisterPlugin();
        SweepCourseModule.DetachInstance();
    }
    return TRUE;
}
