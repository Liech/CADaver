#include "Windows/ProjectExplorer/ProjectWindow.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>

ProjectWindow::ProjectWindow() {}

ProjectWindow::~ProjectWindow() {}

std::string ProjectWindow::getType() const
{
    return "Project";
}

std::string ProjectWindow::getDescription() const
{
    return "Window: Project\n"
           "Title: Project\n"
           "Purpose: Left-docked card-based SceneGraph explorer displaying the Scene hierarchy, flow-layout port tags, and nested active links.\n\n"
           "Controls:\n"
           "  - Filter: Substring search across asset names and types\n"
           "  - Right-Click Node: Asset-specific actions, Rename, Duplicate, Visibility (single/subtree), Detach, Remove (subtree)\n"
           "  - Click Port Pill: Port-specific creation and computation actions\n\n"
           "Dispatched Commands: GetSceneGraph, GetAssets, GetSelectedAssets, CanConnectPorts, ConnectPorts, DisconnectPorts, RenameAsset, DuplicateAsset, RemoveAsset, SetAssetVisibility, "
           "SelectAsset";
}

float ProjectWindow::getWidth() const
{
    return width;
}

void ProjectWindow::setWidth(float newWidth)
{
    width = newWidth;
}

void ProjectWindow::render()
{
    if (!openState)
    {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);

    float minWidth = 200.0f;
    float maxWidth = viewport->WorkSize.x * 0.8f;
    ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, viewport->WorkSize.y), ImVec2(maxWidth, viewport->WorkSize.y));
    ImGui::SetNextWindowSize(ImVec2(width, viewport->WorkSize.y), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus;

    if (ImGui::Begin("Project", nullptr, windowFlags))
    {
        width = ImGui::GetWindowWidth();
        renderToolbar();
        ImGui::Separator();

        viewModel.refresh(*gatedDatabase);

        if (ImGui::BeginChild("ProjectExplorerTree", ImVec2(0.0f, 0.0f), false))
        {
            treeRenderer.render(*gatedDatabase, *windows, viewModel);

            CADacomb::GUID clickedNode;
            if (treeRenderer.consumeRightClickNode(clickedNode))
            {
                contextNode = clickedNode;
                ImGui::OpenPopup("ProjectWindowContextMenu");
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
                    ImGui::OpenPopup("ProjectWindowPortMenu");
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

void ProjectWindow::renderToolbar()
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

void ProjectWindow::renderContextMenu()
{
    if (!ImGui::BeginPopup("ProjectWindowContextMenu"))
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
    if (card.renderContextMenu(*gatedDatabase, *windows, node))
    {
        ImGui::EndPopup();
        return;
    }

    card.renderContextMenuItems(*gatedDatabase, *windows, viewModel, node);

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

    CADacomb::GUID parentAttach  = viewModel.findParentAttachment(contextNode);
    bool           canDetachNode = false;
    if (!parentAttach.isEmpty())
    {
        for (const SceneGraphConnectionItem& conn : viewModel.getConnections())
        {
            if (conn.getConnection() == parentAttach && conn.getParent() != viewModel.getRootNode())
            {
                canDetachNode = true;
                break;
            }
        }
    }
    if (canDetachNode && ImGui::MenuItem("Detach"))
    {
        treeRenderer.detachNode(*gatedDatabase, viewModel, contextNode);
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

void ProjectWindow::renderPortContextMenu()
{
    if (!ImGui::BeginPopup("ProjectWindowPortMenu"))
    {
        return;
    }

    if (viewModel.hasNode(contextPortNode))
    {
        const SceneGraphNodeItem& node = viewModel.getNodes()[viewModel.getNodeIndex(contextPortNode)];
        portContextMenu.render(*gatedDatabase, *windows, contextPortNode, node.getAssetType(), contextPortType);
    }

    ImGui::EndPopup();
}

void ProjectWindow::renderRenamePopup()
{
    if (openRenamePopup)
    {
        ImGui::OpenPopup("Rename Asset##ProjectWindow");
        openRenamePopup = false;
    }

    if (!ImGui::BeginPopupModal("Rename Asset##ProjectWindow", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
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
