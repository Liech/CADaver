#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/LockedAssetMetadata.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/Utility/MatrixJson.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"
#include "Windows/Windows.h"

#include <cstring>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace
{
    void dispatchCardCommand(GatedDatabase& gatedDatabase, Windows& windows, const Polyglot::Node& command)
    {
        if (windows.getCommandQueue())
        {
            windows.getCommandQueue()->enqueue(command);
        }
        else
        {
            gatedDatabase.execute(command);
        }
    }
}

AssetCard::AssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : assetGuid(assetGuid)
  , gatedDatabase(gatedDatabase)
{
}

AssetCard::~AssetCard() {}

const CADacomb::GUID& AssetCard::getId() const
{
    return assetGuid;
}

std::string AssetCard::getName(const ProjectReadView& readView) const
{
    if (const Asset* asset = readView.tryGetAsset(assetGuid))
    {
        return asset->getName();
    }
    if (const LockedAssetMetadata* meta = readView.findLockedMetadata(assetGuid))
    {
        return meta->getName();
    }
    return assetGuid.toString();
}

std::vector<std::unique_ptr<PortTag>> AssetCard::getPortTags(const ProjectReadView& readView) const
{
    std::vector<std::unique_ptr<PortTag>> tags;
    const Asset*                          asset = readView.tryGetAsset(assetGuid);
    if (!asset)
    {
        return tags;
    }

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = asset->getPorts();
    tags.reserve(ports.size());
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : ports)
    {
        if (port)
        {
            tags.push_back(PortTagFactory::getInstance().getTag(port, gatedDatabase, readView));
        }
    }
    return tags;
}

void AssetCard::render(const ProjectReadView& readView, Windows& windows)
{
    std::string nodeIdStr  = assetGuid.toString();
    bool        isSelected = windows.getProjectSnapshot().isAssetSelected(assetGuid);

    ImU32 cardBg     = isSelected ? IM_COL32(36, 52, 74, 240) : IM_COL32(18, 20, 24, 235);
    ImU32 cardBorder = isSelected ? IM_COL32(110, 175, 255, 255) : IM_COL32(60, 65, 75, 220);
    float borderSize = isSelected ? 1.6f : 1.0f;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, cardBg);
    ImGui::PushStyleColor(ImGuiCol_Border, cardBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, borderSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));

    std::string     cardId     = "##AssetCard_" + nodeIdStr;
    ImGuiChildFlags childFlags = ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders;
    if (ImGui::BeginChild(cardId.c_str(), ImVec2(0.0f, 0.0f), childFlags, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
    {
        bool cardDoubleClicked = handleCardInteractions(readView, windows);
        bool hasLeftPorts      = renderMaleAttachPorts(readView);
        if (hasLeftPorts)
        {
            ImGui::SameLine(0.0f, 6.0f);
        }

        ImGui::BeginGroup();
        float groupStartX = ImGui::GetCursorPosX();
        float nameStartX  = renderTitle(readView, windows);
        if (cardDoubleClicked && !isRenaming)
        {
            onDoubleClick(gatedDatabase, windows);
        }
        float contentIndent = nameStartX - groupStartX;
        if (contentIndent > 0.0f)
        {
            ImGui::Indent(contentIndent);
        }
        renderCustomBody(readView);
        renderPortTags(readView, windows);
        if (contentIndent > 0.0f)
        {
            ImGui::Unindent(contentIndent);
        }
        ImGui::EndGroup();

        renderCardContextMenu(readView, windows);
    }
    ImGui::EndChild();

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

bool AssetCard::renderContextMenu(GatedDatabase&, Windows&) const
{
    return false;
}

void AssetCard::renderContextMenuItems(GatedDatabase&, Windows&) const {}

bool AssetCard::canHide() const
{
    return true;
}

void AssetCard::renderCustomBody(const ProjectReadView&) {}

void AssetCard::renderTooltipDetailRows(const ProjectReadView&) const {}

GatedDatabase& AssetCard::getGatedDatabase() const
{
    return gatedDatabase;
}

float AssetCard::renderTitle(const ProjectReadView& readView, Windows& windows)
{
    std::string                nodeIdStr = assetGuid.toString();
    const Asset*               asset     = readView.tryGetAsset(assetGuid);
    const LockedAssetMetadata* meta      = asset ? nullptr : readView.findLockedMetadata(assetGuid);

    bool visible = asset ? asset->getVisible() : (meta ? meta->isVisible() : true);
    if (canHide())
    {
        if (SvgIconRenderer::getInstance().renderVisibilityButton("##Vis_" + nodeIdStr, visible))
        {
            bool recursive = ImGui::GetIO().KeyShift;
            dispatchCardCommand(gatedDatabase,
                                windows,
                                {
                                  {      "type", "SetAssetVisibility" },
                                  {   "version",                    1 },
                                  { "assetGuid",            nodeIdStr },
                                  {   "visible",             !visible },
                                  { "recursive",            recursive }
            });
        }
        ImGui::SameLine(0.0f, 5.0f);
    }

    bool  isDimmed  = canHide() && !visible;
    ImU32 iconColor = isDimmed ? IM_COL32(125, 130, 140, 180) : IM_COL32(235, 240, 248, 255);
    SvgIconRenderer::getInstance().renderIcon(getIcon(), ImGui::GetTextLineHeight(), iconColor);
    {
        ImVec2 iconMin = ImGui::GetItemRectMin();
        ImVec2 iconMax = ImGui::GetItemRectMax();
        if (iconMax.x <= iconMin.x)
        {
            float size = ImGui::GetTextLineHeight();
            iconMax    = ImVec2(iconMin.x + size, iconMin.y + size);
        }
        if (!isRenaming && !ImGui::IsMouseDragging(ImGuiMouseButton_Left) && ImGui::IsMouseHoveringRect(iconMin, iconMax) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
        {
            renderTooltip(readView, windows);
        }
    }
    ImGui::SameLine(0.0f, 6.0f);

    float nameStartX = ImGui::GetCursorPosX();

    if (isRenaming)
    {
        char buffer[256];
        std::strncpy(buffer, renameBuffer.c_str(), sizeof(buffer) - 1);
        buffer[sizeof(buffer) - 1] = '\0';

        if (focusRenameInput)
        {
            ImGui::SetKeyboardFocusHere();
            focusRenameInput = false;
        }

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        ImGuiInputTextFlags flags     = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll;
        bool                submitted = ImGui::InputText(("##InlineRename_" + nodeIdStr).c_str(), buffer, sizeof(buffer), flags);
        renameBuffer                  = std::string(buffer);

        if (ImGui::IsKeyPressed(ImGuiKey_Escape))
        {
            isRenaming = false;
        }
        else if (submitted || ImGui::IsItemDeactivatedAfterEdit())
        {
            if (!renameBuffer.empty())
            {
                dispatchCardCommand(gatedDatabase,
                                    windows,
                                    {
                                      {    "type", "RenameAsset" },
                                      { "version",             1 },
                                      {   "asset",     nodeIdStr },
                                      {    "name",  renameBuffer }
                });
            }
            isRenaming = false;
        }
        else if (ImGui::IsItemDeactivated())
        {
            isRenaming = false;
        }
    }
    else
    {
        if (isDimmed)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        }

        std::string currentName = getName(readView);
        ImGui::TextUnformatted(currentName.c_str());

        if (ImGui::IsMouseHoveringRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()) && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            isRenaming       = true;
            renameBuffer     = currentName;
            focusRenameInput = true;
        }

        if (isDimmed)
        {
            ImGui::PopStyleColor();
        }
    }

    return nameStartX;
}

void AssetCard::renderTooltip(const ProjectReadView& readView, Windows& windows) const
{
    const Asset* asset = readView.tryGetAsset(assetGuid);
    if (!asset)
    {
        if (const LockedAssetMetadata* meta = readView.findLockedMetadata(assetGuid))
        {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(meta->getName().c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("(%s)", meta->getType().c_str());
            ImGui::Separator();
            ImGui::TextDisabled("Updating in background (%.0f%%)", meta->getProgress() * 100.0f);
            ImGui::EndTooltip();
        }
        return;
    }

    bool isSelected = windows.getProjectSnapshot().isAssetSelected(assetGuid);

    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 32.0f);

    ImGui::TextUnformatted(asset->getName().c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)", asset->getType().c_str());

    std::string description = asset->getDescription();
    if (!description.empty())
    {
        ImGui::Separator();
        ImGui::TextWrapped("%s", description.c_str());
    }

    ImGui::Separator();
    ImGui::TextDisabled("ID: %s", assetGuid.toString().c_str());
    ImGui::Text("Revision: %zu", asset->getRevision());

    double sizeBytes = static_cast<double>(asset->getSizeInBytes());
    if (sizeBytes >= 1024.0 * 1024.0)
    {
        ImGui::Text("Memory: %.2f MiB", sizeBytes / (1024.0 * 1024.0));
    }
    else if (sizeBytes >= 1024.0)
    {
        ImGui::Text("Memory: %.1f KiB", sizeBytes / 1024.0);
    }
    else
    {
        ImGui::Text("Memory: %.0f B", sizeBytes);
    }

    ImGui::Text("Visible: %s | Selected: %s", asset->getVisible() ? "yes" : "no", isSelected ? "yes" : "no");

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = asset->getPorts();
    if (!ports.empty())
    {
        ImGui::Text("Ports: %zu", ports.size());
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : ports)
        {
            if (port)
            {
                ImGui::BulletText("%s [%s]", port->getName().c_str(), port->getType().c_str());
            }
        }
    }

    renderTooltipDetailRows(readView);

    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

bool AssetCard::handleCardInteractions(const ProjectReadView& readView, Windows& windows) const
{
    std::string nodeIdStr   = assetGuid.toString();
    ImVec2      startCursor = ImGui::GetCursorScreenPos();
    ImVec2      winSize     = ImGui::GetWindowSize();
    ImVec2      padding     = ImGui::GetStyle().WindowPadding;
    ImVec2      hitSize(winSize.x - padding.x * 2.0f > 1.0f ? winSize.x - padding.x * 2.0f : 1.0f, winSize.y - padding.y * 2.0f > 1.0f ? winSize.y - padding.y * 2.0f : 1.0f);

    ImGui::SetNextItemAllowOverlap();
    ImGui::InvisibleButton(("##CardHit_" + nodeIdStr).c_str(), hitSize);

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        const ImGuiIO& io = ImGui::GetIO();
        dispatchCardCommand(
          gatedDatabase,
          windows,
          {
            {       "type",                                             "SelectAsset" },
            {    "version",                                                         1 },
            {  "assetGuid",                                                 nodeIdStr },
            {       "mode", io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace") },
            { "subObjects",                                                   nullptr }
        });
    }

    bool doubleClicked = ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

    if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        ImGui::OpenPopup(("##AssetCardMenu_" + nodeIdStr).c_str());
    }

    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("SCENEGRAPH_NODE", nodeIdStr.c_str(), nodeIdStr.size() + 1);
        ImGui::TextUnformatted(getName(readView).c_str());
        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
            if (draggedId != assetGuid)
            {
                handleDropOnNode(readView, windows, draggedId);
            }
        }
        if (const ImGuiPayload* portPayload = ImGui::AcceptDragDropPayload("SCENEGRAPH_PORT"))
        {
            std::string raw(static_cast<const char*>(portPayload->Data));
            size_t      sep = raw.find('|');
            if (sep != std::string::npos)
            {
                CADacomb::GUID draggedNodeId(raw.substr(0, sep));
                CADacomb::GUID draggedPortId(raw.substr(sep + 1));
                if (draggedNodeId != assetGuid)
                {
                    handlePortDropOnNode(readView, windows, draggedNodeId, draggedPortId);
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::SetCursorScreenPos(startCursor);
    return doubleClicked;
}

void AssetCard::handleDropOnNode(const ProjectReadView& readView, Windows& windows, const CADacomb::GUID& draggedNodeId) const
{
    const Asset* targetAsset  = readView.tryGetAsset(assetGuid);
    const Asset* draggedAsset = readView.tryGetAsset(draggedNodeId);
    if (!targetAsset || !draggedAsset)
    {
        return;
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& targetPort : targetAsset->getPorts())
    {
        if (!targetPort || targetPort->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            continue;
        }
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& draggedPort : draggedAsset->getPorts())
        {
            if (draggedPort && targetPort->isCompatibleWith(*draggedPort))
            {
                std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort, gatedDatabase, readView);
                dispatchCardCommand(
                  gatedDatabase,
                  windows,
                  {
                    {    "type",            "ConnectNodeToPort" },
                    { "version",                              1 },
                    {    "port", targetPort->getId().toString() },
                    {    "node",       draggedNodeId.toString() },
                    {    "mode",            tag->getModeLabel() }
                });
                return;
            }
        }
    }
}

void AssetCard::handlePortDropOnNode(const ProjectReadView& readView, Windows& windows, const CADacomb::GUID& draggedNodeId, const CADacomb::GUID& draggedPortId) const
{
    const Asset* targetAsset  = readView.tryGetAsset(assetGuid);
    const Asset* draggedAsset = readView.tryGetAsset(draggedNodeId);
    if (!targetAsset || !draggedAsset)
    {
        return;
    }

    std::shared_ptr<const CADacomb::SceneGraph::Port> draggedPort = draggedAsset->getPort(draggedPortId).lock();
    if (!draggedPort)
    {
        return;
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& targetPort : targetAsset->getPorts())
    {
        if (!targetPort || targetPort->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            continue;
        }
        if (targetPort->isCompatibleWith(*draggedPort))
        {
            std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort, gatedDatabase, readView);
            dispatchCardCommand(gatedDatabase,
                                windows,
                                {
                                  {                   "type",                      "ConnectPorts" },
                                  {                "version",                                   1 },
                                  {                   "mode",                 tag->getModeLabel() },
                                  {                 "parent",                assetGuid.toString() },
                                  {             "parentPort",      targetPort->getId().toString() },
                                  {       "parentParameters",             nlohmann::json::array() },
                                  {                  "child",            draggedNodeId.toString() },
                                  {              "childPort",            draggedPortId.toString() },
                                  {        "childParameters",             nlohmann::json::array() },
                                  {            "localOffset", MatrixJson::toJson(glm::dmat4(1.0)) },
                                  { "preserveWorldTransform",                                true }
            });
            return;
        }
    }
}

bool AssetCard::renderMaleAttachPorts(const ProjectReadView& readView) const
{
    const Asset* asset = readView.tryGetAsset(assetGuid);
    if (!asset)
    {
        return false;
    }

    std::string                                              nodeIdStr = assetGuid.toString();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> maleAttachPorts;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : asset->getPorts())
    {
        if (!port || port->getGender() != CADacomb::SceneGraph::PortGender::Male)
        {
            continue;
        }
        std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(port, gatedDatabase, readView);
        if (tag && tag->isAttachPort())
        {
            maleAttachPorts.push_back(port);
        }
    }

    if (maleAttachPorts.empty())
    {
        return false;
    }

    ImGui::BeginGroup();
    for (size_t i = 0; i < maleAttachPorts.size(); i++)
    {
        const std::shared_ptr<CADacomb::SceneGraph::Port>& port = maleAttachPorts[i];
        std::unique_ptr<PortTag>                           tag  = PortTagFactory::getInstance().getTag(port, gatedDatabase, readView);
        tag->render();
        if (ImGui::BeginDragDropSource())
        {
            std::string payload = nodeIdStr + "|" + port->getId().toString();
            ImGui::SetDragDropPayload("SCENEGRAPH_PORT", payload.c_str(), payload.size() + 1);
            ImGui::Text("%s (%s)", getName(readView).c_str(), port->getName().c_str());
            ImGui::EndDragDropSource();
        }
    }
    ImGui::EndGroup();
    return true;
}

void AssetCard::renderPortTags(const ProjectReadView& readView, Windows& windows) const
{
    const Asset* asset = readView.tryGetAsset(assetGuid);
    if (!asset)
    {
        return;
    }

    float spacingX     = ImGui::GetTextLineHeight() * 0.25f;
    float windowRightX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    float lastEndX     = 0.0f;

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : asset->getPorts())
    {
        if (!port)
        {
            continue;
        }
        std::unique_ptr<PortTag> tag      = PortTagFactory::getInstance().getTag(port, gatedDatabase, readView);
        bool                     isOutput = port->getGender() != CADacomb::SceneGraph::PortGender::Male;
        size_t                   limit    = tag->getConnectionLimit();
        if ((!isOutput && tag->isAttachPort()) || (limit != std::numeric_limits<size_t>::max() && tag->getConnections() >= limit))
        {
            continue;
        }

        if (lastEndX > 0.0f && lastEndX + spacingX + PortPillRenderer::computePillWidth(port->getGender()) <= windowRightX)
        {
            ImGui::SameLine(0.0f, spacingX);
        }

        tag->render();
        lastEndX     = ImGui::GetItemRectMax().x;
        bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right);
        tag->handleDragDrop();

        if (isOutput && tag->hasContextMenu())
        {
            std::string popupId = "##PortMenu_" + port->getId().toString();
            if (clicked)
            {
                ImGui::OpenPopup(popupId.c_str());
            }
            if (ImGui::BeginPopup(popupId.c_str()))
            {
                tag->renderContextMenu(windows);
                ImGui::EndPopup();
            }
        }
    }
}

void AssetCard::renderCardContextMenu(const ProjectReadView& readView, Windows& windows)
{
    std::string nodeIdStr = assetGuid.toString();
    if (!ImGui::BeginPopup(("##AssetCardMenu_" + nodeIdStr).c_str()))
    {
        return;
    }

    if (renderContextMenu(gatedDatabase, windows))
    {
        ImGui::EndPopup();
        return;
    }

    renderContextMenuItems(gatedDatabase, windows);

    if (ImGui::MenuItem("Rename..."))
    {
        isRenaming       = true;
        renameBuffer     = getName(readView);
        focusRenameInput = true;
    }

    if (ImGui::MenuItem("Duplicate"))
    {
        dispatchCardCommand(gatedDatabase,
                            windows,
                            {
                              {    "type", "DuplicateAsset" },
                              { "version",                1 },
                              {   "asset",        nodeIdStr }
        });
    }

    const Asset* asset = readView.tryGetAsset(assetGuid);
    if (canHide() && asset)
    {
        bool visible = asset->getVisible();
        if (ImGui::MenuItem(visible ? "Hide Subtree" : "Show Subtree"))
        {
            dispatchCardCommand(gatedDatabase,
                                windows,
                                {
                                  {      "type", "SetAssetVisibility" },
                                  {   "version",                    1 },
                                  { "assetGuid",            nodeIdStr },
                                  {   "visible",             !visible },
                                  { "recursive",                 true }
            });
        }
    }

    const CADacomb::GUID&                                       rootNodeId = readView.getProject().getRootAssetId();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph      = readView.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttach;
    if (graph)
    {
        parentAttach = graph->getParentAttachment(assetGuid).lock();
    }
    bool canDetach = parentAttach && parentAttach->getParentNodeId() != rootNodeId;

    if (canDetach && ImGui::MenuItem("Detach"))
    {
        const Asset* rootAsset = readView.tryGetAsset(rootNodeId);
        if (rootAsset && !rootAsset->getPorts().empty() && rootAsset->getPorts()[0])
        {
            dispatchCardCommand(gatedDatabase,
                                windows,
                                {
                                  {    "type",                          "ConnectNodeToPort" },
                                  { "version",                                            1 },
                                  {    "port", rootAsset->getPorts()[0]->getId().toString() },
                                  {    "node",                                    nodeIdStr },
                                  {    "mode",                                     "Attach" }
            });
        }
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Remove"))
    {
        dispatchCardCommand(gatedDatabase,
                            windows,
                            {
                              {      "type", "RemoveAsset" },
                              {   "version",             1 },
                              { "assetGuid",     nodeIdStr }
        });
    }

    ImGui::EndPopup();
}
