#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Core/Snapshot/AssetDetailQuery.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Snapshot/ProjectSnapshot.h"
#include "Core/Utility/MatrixJson.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <cstring>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

AssetCard::AssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : assetGuid(assetGuid)
  , gatedDatabase(gatedDatabase)
  , snapshot(snapshot)
{
}

AssetCard::~AssetCard() {}

const CADacomb::GUID& AssetCard::getId() const
{
    return assetGuid;
}

std::string AssetCard::getName() const
{
    std::optional<AssetSnapshot> assetSnap = snapshot.findAsset(assetGuid);
    if (assetSnap.has_value())
    {
        return assetSnap->getName();
    }
    return assetGuid.toString();
}

std::vector<std::unique_ptr<PortTag>> AssetCard::getPortTags() const
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {    "type",       "GetNodePorts" },
                             { "version",                    1 },
                             {    "node", assetGuid.toString() }
    })
                           .toJson();

    CadaverPorts::registerPorts();
    CADacomb::SceneGraph::PortFactory&    portFactory = CADacomb::SceneGraph::PortFactory::instance();
    std::vector<std::unique_ptr<PortTag>> tags;
    for (const nlohmann::json& portJson : res.at("ports"))
    {
        std::shared_ptr<CADacomb::SceneGraph::Port> port = portFactory.fromJson(portJson);
        tags.push_back(PortTagFactory::getInstance().getTag(port, gatedDatabase, snapshot));
    }
    return tags;
}

void AssetCard::refreshCachedPorts()
{
    size_t rev = gatedDatabase.getStateRevision();
    if (rev == lastPortsRevision)
    {
        return;
    }

    cachedPorts.clear();
    nlohmann::json portsRes = gatedDatabase
                                .execute({
                                  {    "type",       "GetNodePorts" },
                                  { "version",                    1 },
                                  {    "node", assetGuid.toString() }
    })
                                .toJson();
    if (portsRes.value("type", std::string()) == "GetNodePorts")
    {
        CadaverPorts::registerPorts();
        CADacomb::SceneGraph::PortFactory& portFactory = CADacomb::SceneGraph::PortFactory::instance();
        for (const nlohmann::json& portJson : portsRes.at("ports"))
        {
            std::shared_ptr<CADacomb::SceneGraph::Port> port = portFactory.fromJson(portJson);
            if (port)
            {
                cachedPorts.push_back(port);
            }
        }
    }
    lastPortsRevision = rev;
}

void AssetCard::render(Windows& windows)
{
    std::string                  nodeIdStr  = assetGuid.toString();
    std::optional<AssetSnapshot> assetSnap  = snapshot.findAsset(assetGuid);
    bool                         isSelected = assetSnap.has_value() && assetSnap->isSelected();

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
        refreshCachedPorts();
        bool cardDoubleClicked = handleCardInteractions();
        bool hasLeftPorts      = renderMaleAttachPorts();
        if (hasLeftPorts)
        {
            ImGui::SameLine(0.0f, 6.0f);
        }

        ImGui::BeginGroup();
        float groupStartX = ImGui::GetCursorPosX();
        float nameStartX  = renderTitle();
        if (cardDoubleClicked && !isRenaming)
        {
            onDoubleClick(gatedDatabase, windows);
        }
        float contentIndent = nameStartX - groupStartX;
        if (contentIndent > 0.0f)
        {
            ImGui::Indent(contentIndent);
        }
        renderCustomBody();
        renderPortTags(windows);
        if (contentIndent > 0.0f)
        {
            ImGui::Unindent(contentIndent);
        }
        ImGui::EndGroup();

        renderCardContextMenu(windows);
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

void AssetCard::renderCustomBody() {}

void AssetCard::renderTooltipDetails() const
{
    std::optional<AssetSnapshot> assetSnap = snapshot.findAsset(assetGuid);
    if (!assetSnap.has_value())
    {
        return;
    }
    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }
    ImGui::Separator();
    ImGui::TextDisabled("Live details");
    renderTooltipDetailRows(details.getData());
}

void AssetCard::renderTooltipDetailRows(const Polyglot::Node&) const {}

GatedDatabase& AssetCard::getGatedDatabase() const
{
    return gatedDatabase;
}

const ProjectSnapshot& AssetCard::getSnapshot() const
{
    return snapshot;
}

float AssetCard::renderTitle()
{
    std::string                  nodeIdStr = assetGuid.toString();
    std::optional<AssetSnapshot> assetSnap = snapshot.findAsset(assetGuid);

    bool visible = assetSnap.has_value() ? assetSnap->isVisible() : true;
    if (canHide())
    {
        if (SvgIconRenderer::getInstance().renderVisibilityButton("##Vis_" + nodeIdStr, visible))
        {
            bool recursive = ImGui::GetIO().KeyShift;
            gatedDatabase.execute({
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
            renderTooltip();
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
                gatedDatabase.execute({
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

        std::string currentName = getName();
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

void AssetCard::renderTooltip() const
{
    std::optional<AssetSnapshot> assetSnap = snapshot.findAsset(assetGuid);
    if (!assetSnap.has_value())
    {
        return;
    }

    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 32.0f);

    ImGui::TextUnformatted(assetSnap->getName().c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)", assetSnap->getType().c_str());

    if (!assetSnap->getDescription().empty())
    {
        ImGui::Separator();
        ImGui::TextWrapped("%s", assetSnap->getDescription().c_str());
    }

    ImGui::Separator();
    ImGui::TextDisabled("ID: %s", assetGuid.toString().c_str());
    ImGui::Text("Revision: %zu", assetSnap->getRevision());

    double sizeBytes = static_cast<double>(assetSnap->getSizeInBytes());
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

    ImGui::Text("Visible: %s | Selected: %s", assetSnap->isVisible() ? "yes" : "no", assetSnap->isSelected() ? "yes" : "no");

    const std::vector<PortSnapshot>& ports = assetSnap->getPorts();
    if (!ports.empty())
    {
        ImGui::Text("Ports: %zu", ports.size());
        for (const PortSnapshot& port : ports)
        {
            ImGui::BulletText("%s [%s]", port.getName().c_str(), port.getType().c_str());
        }
    }

    renderTooltipDetails();

    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

bool AssetCard::handleCardInteractions() const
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
        gatedDatabase.execute({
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
        ImGui::TextUnformatted(getName().c_str());
        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
            if (draggedId != assetGuid)
            {
                handleDropOnNode(draggedId);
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
                    handlePortDropOnNode(draggedNodeId, draggedPortId);
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::SetCursorScreenPos(startCursor);
    return doubleClicked;
}

void AssetCard::handleDropOnNode(const CADacomb::GUID& draggedNodeId) const
{
    nlohmann::json targetPortsRes  = gatedDatabase
                                       .execute({
                                         {    "type",       "GetNodePorts" },
                                         { "version",                    1 },
                                         {    "node", assetGuid.toString() }
    })
                                       .toJson();
    nlohmann::json draggedPortsRes = gatedDatabase
                                       .execute({
                                         {    "type",           "GetNodePorts" },
                                         { "version",                        1 },
                                         {    "node", draggedNodeId.toString() }
    })
                                       .toJson();
    if (targetPortsRes.at("type").get<std::string>() != "GetNodePorts" || draggedPortsRes.at("type").get<std::string>() != "GetNodePorts")
    {
        return;
    }

    CadaverPorts::registerPorts();
    CADacomb::SceneGraph::PortFactory&                       portFactory = CADacomb::SceneGraph::PortFactory::instance();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> targetPorts;
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> draggedPorts;
    for (const nlohmann::json& portJson : targetPortsRes.at("ports"))
    {
        targetPorts.push_back(portFactory.fromJson(portJson));
    }
    for (const nlohmann::json& portJson : draggedPortsRes.at("ports"))
    {
        draggedPorts.push_back(portFactory.fromJson(portJson));
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& targetPort : targetPorts)
    {
        if (targetPort->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            continue;
        }
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& draggedPort : draggedPorts)
        {
            if (targetPort->isCompatibleWith(*draggedPort))
            {
                std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort, gatedDatabase, snapshot);
                gatedDatabase.execute({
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

void AssetCard::handlePortDropOnNode(const CADacomb::GUID& draggedNodeId, const CADacomb::GUID& draggedPortId) const
{
    nlohmann::json targetPortsRes  = gatedDatabase
                                       .execute({
                                         {    "type",       "GetNodePorts" },
                                         { "version",                    1 },
                                         {    "node", assetGuid.toString() }
    })
                                       .toJson();
    nlohmann::json draggedPortsRes = gatedDatabase
                                       .execute({
                                         {    "type",           "GetNodePorts" },
                                         { "version",                        1 },
                                         {    "node", draggedNodeId.toString() }
    })
                                       .toJson();
    if (targetPortsRes.at("type").get<std::string>() != "GetNodePorts" || draggedPortsRes.at("type").get<std::string>() != "GetNodePorts")
    {
        return;
    }

    CadaverPorts::registerPorts();
    CADacomb::SceneGraph::PortFactory&          portFactory = CADacomb::SceneGraph::PortFactory::instance();
    std::shared_ptr<CADacomb::SceneGraph::Port> draggedPort;
    for (const nlohmann::json& portJson : draggedPortsRes.at("ports"))
    {
        std::shared_ptr<CADacomb::SceneGraph::Port> p = portFactory.fromJson(portJson);
        if (p && p->getId() == draggedPortId)
        {
            draggedPort = p;
            break;
        }
    }
    if (!draggedPort)
    {
        return;
    }

    for (const nlohmann::json& portJson : targetPortsRes.at("ports"))
    {
        std::shared_ptr<CADacomb::SceneGraph::Port> targetPort = portFactory.fromJson(portJson);
        if (!targetPort || targetPort->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            continue;
        }
        if (targetPort->isCompatibleWith(*draggedPort))
        {
            std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort, gatedDatabase, snapshot);
            gatedDatabase.execute({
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

bool AssetCard::renderMaleAttachPorts() const
{
    std::string                                              nodeIdStr = assetGuid.toString();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> maleAttachPorts;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : cachedPorts)
    {
        if (!port || port->getGender() != CADacomb::SceneGraph::PortGender::Male)
        {
            continue;
        }
        std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(port, gatedDatabase, snapshot);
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
        std::unique_ptr<PortTag>                           tag  = PortTagFactory::getInstance().getTag(port, gatedDatabase, snapshot);
        tag->render();
        if (ImGui::BeginDragDropSource())
        {
            std::string payload = nodeIdStr + "|" + port->getId().toString();
            ImGui::SetDragDropPayload("SCENEGRAPH_PORT", payload.c_str(), payload.size() + 1);
            ImGui::Text("%s (%s)", getName().c_str(), port->getName().c_str());
            ImGui::EndDragDropSource();
        }
    }
    ImGui::EndGroup();
    return true;
}

void AssetCard::renderPortTags(Windows& windows) const
{
    float spacingX     = ImGui::GetTextLineHeight() * 0.25f;
    float windowRightX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    float lastEndX     = 0.0f;

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : cachedPorts)
    {
        std::unique_ptr<PortTag> tag      = PortTagFactory::getInstance().getTag(port, gatedDatabase, snapshot);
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

void AssetCard::renderCardContextMenu(Windows& windows)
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
        renameBuffer     = getName();
        focusRenameInput = true;
    }

    if (ImGui::MenuItem("Duplicate"))
    {
        gatedDatabase.execute({
          {    "type", "DuplicateAsset" },
          { "version",                1 },
          {   "asset",        nodeIdStr }
        });
    }

    std::optional<AssetSnapshot> assetSnap = snapshot.findAsset(assetGuid);
    if (canHide() && assetSnap.has_value())
    {
        bool visible = assetSnap->isVisible();
        if (ImGui::MenuItem(visible ? "Hide Subtree" : "Show Subtree"))
        {
            gatedDatabase.execute({
              {      "type", "SetAssetVisibility" },
              {   "version",                    1 },
              { "assetGuid",            nodeIdStr },
              {   "visible",             !visible },
              { "recursive",                 true }
            });
        }
    }

    const CADacomb::GUID&             rootNodeId   = snapshot.getRootNodeId();
    std::optional<ConnectionSnapshot> parentAttach = snapshot.findParentAttachment(assetGuid);
    bool                              canDetach    = parentAttach.has_value() && parentAttach->getParentNodeId() != rootNodeId;

    if (canDetach && ImGui::MenuItem("Detach"))
    {
        const std::vector<PortSnapshot>& rootPorts = snapshot.getRootPorts();
        if (!rootPorts.empty())
        {
            gatedDatabase.execute({
              {                   "type",                            "ConnectPorts" },
              {                "version",                                         1 },
              {                   "mode",                                  "Attach" },
              {                 "parent",                     rootNodeId.toString() },
              {             "parentPort",           rootPorts[0].getId().toString() },
              {       "parentParameters",                   nlohmann::json::array() },
              {                  "child",                                 nodeIdStr },
              {              "childPort", parentAttach->getChildPortId().toString() },
              {        "childParameters",                   nlohmann::json::array() },
              {            "localOffset",       MatrixJson::toJson(glm::dmat4(1.0)) },
              { "preserveWorldTransform",                                      true }
            });
        }
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Remove"))
    {
        gatedDatabase.execute({
          {      "type", "RemoveAsset" },
          {   "version",             1 },
          { "assetGuid",     nodeIdStr }
        });
    }

    ImGui::EndPopup();
}
