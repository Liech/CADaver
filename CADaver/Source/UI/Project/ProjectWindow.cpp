#include "UI/Project/ProjectWindow.h"

#include "CADacomb/Util/GUID.h"
#include "Component/LoadFileDialog.h"
#include "Execution/GatedDatabase.h"
#include "UI/ContextMenu/AssetContextMenuRenderer.h"
#include "UI/ContextMenu/ProgressAssetContextMenu.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/Project/TaskNotificationModal.h"
#include "Windows/Windows.h"

#include <filesystem>
#include <imgui.h>

ProjectWindow::ProjectWindow()
  : contextMenuRenderer(std::make_unique<AssetContextMenuRenderer>())
{
}

ProjectWindow::~ProjectWindow() {}

float ProjectWindow::getWidth() const
{
    return width;
}

void ProjectWindow::setWidth(float newWidth)
{
    width = newWidth;
}

void ProjectWindow::render(GatedDatabase& gatedDatabase, Windows& windows)
{
    Polyglot::Node response   = gatedDatabase.execute({
      {    "type", "GetAssets" },
      { "version",           1 }
    });
    nlohmann::json assetsJson = response.toJson().value("assets", nlohmann::json::array());

    Polyglot::Node selectionRes = gatedDatabase.execute({
      {    "type", "GetSelectedAssets" },
      { "version",                   1 }
    });
    nlohmann::json selectedArr  = selectionRes.toJson().value("assetGuids", nlohmann::json::array());

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);

    float minWidth = 150.0f;
    float maxWidth = viewport->WorkSize.x * 0.8f;
    ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, viewport->WorkSize.y), ImVec2(maxWidth, viewport->WorkSize.y));
    ImGui::SetNextWindowSize(ImVec2(width, viewport->WorkSize.y), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_MenuBar;

    if (ImGui::Begin("Project", nullptr, windowFlags))
    {
        width = ImGui::GetWindowWidth();

        renderMenuBar(!assetsJson.empty(), windows);

        if (assetsJson.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No assets loaded");
        }
        else
        {
            for (const auto& assetItem : assetsJson)
            {
                CADacomb::GUID assetGuid(assetItem.value("assetGuid", ""));
                std::string    assetName = assetItem.value("name", "");
                std::string    assetType = assetItem.value("type", "");

                if (assetType == "Progress")
                {
                    std::string operationName = assetItem.value("operationName", assetName);
                    float       p             = assetItem.value("progress", 0.0f);
                    bool        isReady       = assetItem.value("isReady", false);

                    ImGui::TextUnformatted(assetName.c_str());
                    ImGui::ProgressBar(p, ImVec2(-1.0f, 14.0f));

                    std::string popupId = "ProgressBarContext##" + assetGuid.toString();
                    if (ImGui::BeginPopupContextItem(popupId.c_str()))
                    {
                        ProgressAssetContextMenu progressMenu;
                        progressMenu.render(gatedDatabase, windows, assetGuid);
                        ImGui::EndPopup();
                    }

                    if (isReady)
                    {
                        std::string st = assetItem.value("taskStatus", "");
                        if (!st.empty() && st != "Success" && st != "Canceled")
                        {
                            windows.open("TaskNotification");
                            auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(windows.get("TaskNotification"));
                            if (modal)
                            {
                                std::string err = assetItem.value("taskError", "");
                                if (err.empty())
                                {
                                    err = st;
                                }
                                modal->setMessage("Operation '" + operationName + "' failed: " + err);
                            }
                        }
                    }
                    continue;
                }

                bool isSelected = false;
                for (const auto& selGuid : selectedArr)
                {
                    if (selGuid.get<std::string>() == assetGuid.toString())
                    {
                        isSelected = true;
                        break;
                    }
                }

                bool        isVisible = assetItem.value("visible", true);
                std::string eyeBtnId  = "##Visibility_" + assetGuid.toString();
                if (renderVisibilityButton(eyeBtnId, isVisible))
                {
                    gatedDatabase.execute({
                      {      "type", "SetAssetVisibility" },
                      {   "version",                    1 },
                      { "assetGuid", assetGuid.toString() },
                      {   "visible",           !isVisible },
                      { "recursive",                false }
                    });
                }
                ImGui::SameLine();

                nlohmann::json     components = assetItem.value("components", nlohmann::json::array());
                ImGuiTreeNodeFlags nodeFlags  = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
                if (isSelected)
                {
                    nodeFlags |= ImGuiTreeNodeFlags_Selected;
                }
                if (components.empty())
                {
                    nodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
                }

                std::string assetLabel = assetName + " [" + assetType + "]##" + assetGuid.toString();
                bool        nodeOpen   = ImGui::TreeNodeEx(assetLabel.c_str(), nodeFlags);

                if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && (components.empty() || !ImGui::IsItemToggledOpen()))
                {
                    const ImGuiIO& io = ImGui::GetIO();
                    gatedDatabase.execute({
                      {       "type",                                             "SelectAsset" },
                      {    "version",                                                         1 },
                      {  "assetGuid",                                      assetGuid.toString() },
                      {       "mode", io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace") },
                      { "subObjects",                                                   nullptr }
                    });
                }

                if (contextMenuRenderer)
                {
                    contextMenuRenderer->render(gatedDatabase, windows, assetGuid, assetType);
                }

                if (nodeOpen && !components.empty())
                {
                    for (const auto& compItem : components)
                    {
                        CADacomb::GUID compGuid(compItem.value("componentGuid", ""));
                        std::string    compName = compItem.value("name", "");
                        std::string    compType = compItem.value("type", "");

                        bool compSelected = false;
                        for (const auto& selGuid : selectedArr)
                        {
                            if (selGuid.get<std::string>() == compGuid.toString())
                            {
                                compSelected = true;
                                break;
                            }
                        }

                        std::string        compLabel = compName + " (" + compType + ")##" + compGuid.toString();
                        ImGuiTreeNodeFlags leafFlags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
                        if (compSelected)
                        {
                            leafFlags |= ImGuiTreeNodeFlags_Selected;
                        }
                        ImGui::TreeNodeEx(compLabel.c_str(), leafFlags);

                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
                        {
                            const ImGuiIO& io = ImGui::GetIO();
                            gatedDatabase.execute({
                              {       "type",                                             "SelectAsset" },
                              {    "version",                                                         1 },
                              {  "assetGuid",                                       compGuid.toString() },
                              {       "mode", io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace") },
                              { "subObjects",                                                   nullptr }
                            });
                        }

                        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
                        {
                            if (compType == "TextNote")
                            {
                                windows.open("TextNoteEdit");
                                auto editWin = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
                                if (editWin)
                                {
                                    editWin->setTarget(assetGuid, compGuid);
                                }
                            }
                            else if (compType == "RigidBody")
                            {
                                windows.open("RigidBodyEdit");
                                auto editWin = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
                                if (editWin)
                                {
                                    editWin->setTarget(assetGuid, compGuid);
                                }
                            }
                            else if (compType == "SoftBody")
                            {
                                windows.open("SoftBodyEdit");
                                auto editWin = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
                                if (editWin)
                                {
                                    editWin->setTarget(assetGuid, compGuid);
                                }
                            }
                        }

                        std::string compContextId = "ComponentContext##" + compGuid.toString();
                        if (ImGui::BeginPopupContextItem(compContextId.c_str()))
                        {
                            if (compType == "TextNote" && ImGui::MenuItem("Edit Note..."))
                            {
                                windows.open("TextNoteEdit");
                                auto editWin = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
                                if (editWin)
                                {
                                    editWin->setTarget(assetGuid, compGuid);
                                }
                            }
                            else if (compType == "RigidBody" && ImGui::MenuItem("Edit RigidBody..."))
                            {
                                windows.open("RigidBodyEdit");
                                auto editWin = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
                                if (editWin)
                                {
                                    editWin->setTarget(assetGuid, compGuid);
                                }
                            }
                            else if (compType == "SoftBody" && ImGui::MenuItem("Edit SoftBody..."))
                            {
                                windows.open("SoftBodyEdit");
                                auto editWin = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
                                if (editWin)
                                {
                                    editWin->setTarget(assetGuid, compGuid);
                                }
                            }
                            else if (compType == "UV" && ImGui::MenuItem("Load Texture..."))
                            {
                                LoadFileDialog dialog;
                                dialog.addFilter("Image File", { "png", "jpg", "jpeg", "bmp", "tga" });
                                dialog.execute();

                                if (!dialog.isCanceled())
                                {
                                    std::string    filePath = dialog.getResultPath();
                                    std::string    texName  = std::filesystem::path(filePath).stem().string();
                                    Polyglot::Node command  = {
                                        {      "type", "AddTextureComponent" },
                                        {   "version",                     1 },
                                        { "assetGuid",  assetGuid.toString() },
                                        {      "name",               texName },
                                        {    "source",              filePath }
                                    };
                                    gatedDatabase.execute(command);
                                }
                            }

                            if (ImGui::MenuItem("Remove Component"))
                            {
                                Polyglot::Node command = {
                                    {          "type",    "RemoveComponent" },
                                    {       "version",                    1 },
                                    { "componentGuid",  compGuid.toString() },
                                    {     "assetGuid", assetGuid.toString() }
                                };
                                gatedDatabase.execute(command);
                            }
                            ImGui::EndPopup();
                        }
                    }
                    ImGui::TreePop();
                }
            }
        }
    }
    ImGui::End();
}

void ProjectWindow::renderMenuBar(bool hasAssets, Windows& windows)
{
    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Clear Project...", nullptr, false, hasAssets))
            {
                windows.open("ClearProject");
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
}

bool ProjectWindow::renderVisibilityButton(const std::string& buttonId, bool isVisible)
{
    float btnSize = ImGui::GetTextLineHeight();
    bool  clicked = ImGui::Button(buttonId.c_str(), ImVec2(btnSize, btnSize));

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      btnMin   = ImGui::GetItemRectMin();
    ImVec2      btnMax   = ImGui::GetItemRectMax();
    ImVec2      center((btnMin.x + btnMax.x) * 0.5f, (btnMin.y + btnMax.y) * 0.5f);

    float rx = btnSize * 0.36f;
    float ry = btnSize * 0.20f;

    ImU32 iconColor = ImGui::GetColorU32(isVisible ? ImGuiCol_Text : ImGuiCol_TextDisabled);

    ImVec2 leftCorner(center.x - rx, center.y);
    ImVec2 rightCorner(center.x + rx, center.y);
    ImVec2 topMid(center.x, center.y - ry);
    ImVec2 botMid(center.x, center.y + ry);

    drawList->AddLine(leftCorner, topMid, iconColor, 1.3f);
    drawList->AddLine(topMid, rightCorner, iconColor, 1.3f);
    drawList->AddLine(rightCorner, botMid, iconColor, 1.3f);
    drawList->AddLine(botMid, leftCorner, iconColor, 1.3f);

    if (isVisible)
    {
        drawList->AddCircleFilled(center, btnSize * 0.11f, iconColor, 12);
    }
    else
    {
        drawList->AddLine(ImVec2(center.x - rx, center.y + ry * 1.2f), ImVec2(center.x + rx, center.y - ry * 1.2f), iconColor, 1.3f);
    }

    return clicked;
}
