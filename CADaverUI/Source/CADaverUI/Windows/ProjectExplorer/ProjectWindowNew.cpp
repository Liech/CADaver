#include "Windows/ProjectExplorer/ProjectWindowNew.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>

ProjectWindowNew::ProjectWindowNew() {}

ProjectWindowNew::~ProjectWindowNew() {}

std::string ProjectWindowNew::getType() const
{
    return "ProjectWindowNew";
}

std::string ProjectWindowNew::getDescription() const
{
    return "Window: ProjectWindowNew\n"
           "Title: Project Explorer (New)\n"
           "Purpose: Card-based SceneGraph explorer displaying the Scene hierarchy, unattached nodes, flow-layout port tags, and nested active links.\n\n"
           "Controls:\n"
           "  - Filter: Substring search across asset names and types\n"
           "  - Right-Click Node: Edit, Rename, Duplicate, Visibility (single/subtree), Detach, Remove (subtree)\n\n"
           "Dispatched Commands: GetSceneGraph, GetAssets, GetSelectedAssets, CanConnectPorts, ConnectPorts, DisconnectPorts, RenameAsset, DuplicateAsset, RemoveAsset, SetAssetVisibility, "
           "SelectAsset";
}

void ProjectWindowNew::render()
{
    if (!openState)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(340.0f, 640.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Project Explorer (New)", &openState))
    {
        handleEscapeClose();
        renderToolbar();
        ImGui::Separator();

        viewModel.refresh(*gatedDatabase);

        if (ImGui::BeginChild("ProjectExplorerTree", ImVec2(0.0f, 0.0f), false))
        {
            treeRenderer.render(*gatedDatabase, viewModel);

            CADacomb::GUID clickedNode;
            if (treeRenderer.consumeRightClickNode(clickedNode))
            {
                contextNode = clickedNode;
                ImGui::OpenPopup("ProjectWindowNewContextMenu");
            }

            CADacomb::GUID clickedPortNodeId;
            std::string    clickedPortType;
            if (treeRenderer.consumePortClick(clickedPortNodeId, clickedPortType) && viewModel.hasNode(clickedPortNodeId))
            {
                const SceneGraphNodeItem& clickedPortNode = viewModel.getNodes()[viewModel.getNodeIndex(clickedPortNodeId)];
                if (portContextMenu.hasItems(clickedPortType, clickedPortNode.getAssetType()))
                {
                    contextPortNode = clickedPortNodeId;
                    contextPortType = clickedPortType;
                    ImGui::OpenPopup("ProjectWindowNewPortMenu");
                }
            }

            renderContextMenu();
            renderPortContextMenu();
            renderRenamePopup();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void ProjectWindowNew::renderToolbar()
{
    char buffer[256];
    std::strncpy(buffer, filterBuffer.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputTextWithHint("##Filter", "Filter...", buffer, sizeof(buffer)))
    {
        filterBuffer = std::string(buffer);
        treeRenderer.setFilter(filterBuffer);
    }
}

void ProjectWindowNew::renderContextMenu()
{
    if (!ImGui::BeginPopup("ProjectWindowNewContextMenu"))
    {
        return;
    }

    if (!viewModel.hasNode(contextNode))
    {
        ImGui::EndPopup();
        return;
    }

    const SceneGraphNodeItem& node = viewModel.getNodes()[viewModel.getNodeIndex(contextNode)];
    if (node.getIsRoot())
    {
        ImGui::TextDisabled("Scene Root");
        ImGui::EndPopup();
        return;
    }

    const AssetCard& card = treeRenderer.getCardFactory().getCard(node.getAssetType());
    if (card.renderContextMenu(*gatedDatabase, windows, node))
    {
        ImGui::EndPopup();
        return;
    }

    card.renderContextMenuItems(*gatedDatabase, windows, viewModel, node);

    if (ImGui::MenuItem("Rename..."))
    {
        renameBuffer    = node.getName();
        openRenamePopup = true;
    }

    if (ImGui::MenuItem("Duplicate"))
    {
        gatedDatabase->execute({
          {    "type",       "DuplicateAsset" },
          { "version",                      1 },
          {   "asset", contextNode.toString() }
        });
    }

    if (node.getHasVisualRepresentation())
    {
        if (ImGui::MenuItem(node.getVisible() ? "Hide" : "Show"))
        {
            gatedDatabase->execute({
              {      "type",   "SetAssetVisibility" },
              {   "version",                      1 },
              { "assetGuid", contextNode.toString() },
              {   "visible",     !node.getVisible() },
              { "recursive",                  false }
            });
        }

        if (ImGui::MenuItem(node.getVisible() ? "Hide Subtree" : "Show Subtree"))
        {
            gatedDatabase->execute({
              {      "type",   "SetAssetVisibility" },
              {   "version",                      1 },
              { "assetGuid", contextNode.toString() },
              {   "visible",     !node.getVisible() },
              { "recursive",                   true }
            });
        }
    }

    CADacomb::GUID parentAttach = viewModel.findParentAttachment(contextNode);
    if (!parentAttach.isEmpty() && ImGui::MenuItem("Detach"))
    {
        gatedDatabase->execute({
          {       "type",       "DisconnectPorts" },
          {    "version",                       1 },
          { "connection", parentAttach.toString() }
        });
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Remove (Subtree)"))
    {
        gatedDatabase->execute({
          {      "type",          "RemoveAsset" },
          {   "version",                      1 },
          { "assetGuid", contextNode.toString() }
        });
    }

    ImGui::EndPopup();
}

void ProjectWindowNew::renderPortContextMenu()
{
    if (!ImGui::BeginPopup("ProjectWindowNewPortMenu"))
    {
        return;
    }

    if (viewModel.hasNode(contextPortNode))
    {
        const SceneGraphNodeItem& node = viewModel.getNodes()[viewModel.getNodeIndex(contextPortNode)];
        portContextMenu.render(*gatedDatabase, windows, contextPortNode, node.getAssetType(), contextPortType);
    }

    ImGui::EndPopup();
}

void ProjectWindowNew::renderRenamePopup()
{
    if (openRenamePopup)
    {
        ImGui::OpenPopup("Rename Asset##ProjectWindowNew");
        openRenamePopup = false;
    }

    if (!ImGui::BeginPopupModal("Rename Asset##ProjectWindowNew", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    char buffer[256];
    std::strncpy(buffer, renameBuffer.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    bool submitted = ImGui::InputText("Name", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue);
    renameBuffer   = std::string(buffer);

    if (submitted || ImGui::Button("OK"))
    {
        gatedDatabase->execute({
          {    "type",          "RenameAsset" },
          { "version",                      1 },
          {   "asset", contextNode.toString() },
          {    "name",           renameBuffer }
        });
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}
