#include "Sweep.h"
#include "BPProjectTree/BPProjectTreeDef.h"
#include "BPProjectTree/BPProjectTree.h"
#include "BPProjectTree/BPProjectTreeManager.h"

namespace course
{
namespace
{
using namespace BIMBase::ProjectTree;
constexpr auto TreeName = L"扫掠体结构树";
constexpr auto TreeClass = L"SweepProjectTree";

class SweepProjectTree final : public BPProjectTree
{
public:
    void refresh(BPProjectR project)
    {
        project_ = &project;
        auto* root = getRootNode();
        if (!root)
            return;
        bindings_.clear();
        for (auto* child : root->getChildNodes())
            deleteTreeNode(child, false);

        BPDataList entries;
        BPDataUtil::getDataFromSchemaName(entries, SchemaNameW, ClassNameW, project);
        BPTreeNodeParam parameters;
        parameters.nodeType = BPTreeNodeType::enScene;
        for (const auto& entry : entries)
        {
            Sweep sweep;
            if (!entry.isValid() || !loadSweep(sweep, *entry))
                continue;
            parameters.wsNodeName = sweep.title;
            if (auto* node = addTreeNode(root, parameters))
                bindings_.emplace(node->getNodeId(), entry->getDataKey());
        }
        setNodeFold(root->getNodeId(), false);
    }

private:
    BPDataPtr dataFor(BPTreeNodeP node) const
    {
        if (!node || !project_)
            return nullptr;
        const auto it = bindings_.find(node->getNodeId());
        return it == bindings_.end() ? BPDataPtr() : BPDataUtil::getDataByKey(it->second, *project_);
    }

    void _onDbClick(BPTreeNodeP node) override
    {
        const auto data = dataFor(node);
        if (data.isNull())
            return;
        pset<BPEntityId> ids;
        BPEntityUtil::getEntitiesWithData(ids, *project_, data->getDataKey());
        const auto* activeModel = project_->getActiveModel();
        if (!activeModel)
            return;
        for (const auto& id : ids)
        {
            if (id.m_modelId != activeModel->getModelId())
                continue;
            BPEntity entity(id, *project_);
            if (entity.isValid())
            {
                BPSelectionSetManager::getInstance().replaceWithEntity(&entity);
                return;
            }
        }
        report(L"请切换到该构件所在的模型后，双击节点选中构件。");
    }

    void _posRename(BPTreeNodeP node, std::wstring oldName) override
    {
        if (restoring_)
            return;
        const auto data = dataFor(node);
        Sweep sweep;
        if (data.isNull() || !loadSweep(sweep, *data))
            return;
        sweep.title = node->getName();
        if (!updateSweep(sweep, *project_))
        {
            restoring_ = true;
            renameTreeNode(node, oldName);
            restoring_ = false;
            report(L"构件重命名失败。名称应包含 1 至 80 个字符。");
        }
    }

    BPProjectP project_ = nullptr;
    std::map<long long, BPDataKey> bindings_;
    bool restoring_ = false;
};

REGISTERPJTCLASS(SweepProjectTree)
}

void showSweepTree()
{
    auto* project = BPApplication::getInstance().getProjectManager()->getMainProject();
    if (!project)
    {
        report(L"请先打开或新建一个 BIMBase 工程。");
        return;
    }
    auto& manager = BPProjectTreeManager::getInstance();
    auto* tree = manager.getProjectTreeByName(project, TreeName, TreeClass);
    if (!tree)
        tree = manager.createNewProjectTree(project, TreeName, TreeClass);
    if (!tree)
    {
        report(L"无法创建扫掠体结构树。");
        return;
    }
    static_cast<SweepProjectTree*>(tree)->refresh(*project);
    manager.setAvticeProjectTree(tree, true);
}
}
