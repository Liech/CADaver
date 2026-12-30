#include "Windows/Asset/Specialized/RectRegionEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Region/Rect/RectRegionAsset.h"

#include <glm/glm.hpp>
#include <imgui.h>
#include <vector>

RectRegionEditWindow::RectRegionEditWindow() {}

RectRegionEditWindow::~RectRegionEditWindow() {}

std::string RectRegionEditWindow::getType() const
{
    return "RectRegionEdit";
}

std::string RectRegionEditWindow::getDescription() const
{
    return "Window: RectRegionEdit\n"
           "Title: Rect Region Editor\n"
           "Purpose: Interactive editor for creating and updating RectRegionAsset local 2D min/max bounds.\n\n"
           "Dispatched Commands: CreateRectRegion, UpdateRectRegion";
}

void RectRegionEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    if (currentAssetGuid != targetGuid)
    {
        currentAssetGuid  = targetGuid;
        cachedRevision    = std::numeric_limits<size_t>::max();
        hasUnsavedChanges = false;
        needsSync         = true;
    }
}

void RectRegionEditWindow::syncFromDatabase()
{
    const ProjectReadView* readView = getReadView();
    if (!readView || currentAssetGuid.isEmpty())
    {
        return;
    }

    const auto* rectAsset = dynamic_cast<const RectRegionAsset*>(readView->tryGetAsset(currentAssetGuid));
    if (!rectAsset)
    {
        if (!readView->isLockedExclusive(currentAssetGuid))
        {
            currentAssetGuid = CADacomb::GUID();
            needsSync        = false;
        }
        return;
    }

    size_t rev = rectAsset->getRevision();
    if (!needsSync && rev == cachedRevision)
    {
        return;
    }

    cachedName          = rectAsset->getName();
    cachedRevision      = rev;
    const AABB2& bounds = rectAsset->getBounds();
    cachedMin           = glm::vec2(bounds.getMin());
    cachedMax           = glm::vec2(bounds.getMax());
    hasUnsavedChanges   = false;
    needsSync           = false;
}

void RectRegionEditWindow::commitBounds()
{
    if (currentAssetGuid.isEmpty())
    {
        return;
    }

    glm::vec2 minToSave = glm::min(cachedMin, cachedMax);
    glm::vec2 maxToSave = glm::max(cachedMin, cachedMax);
    cachedMin           = minToSave;
    cachedMax           = maxToSave;
    hasUnsavedChanges   = false;

    enqueueCommand({
      {      "type",                                                                                "UpdateRectRegion" },
      {   "version",                                                                                                 1 },
      { "assetGuid",                                                                       currentAssetGuid.toString() },
      {       "min", std::vector<Polyglot::Node>{ static_cast<double>(minToSave.x), static_cast<double>(minToSave.y) } },
      {       "max", std::vector<Polyglot::Node>{ static_cast<double>(maxToSave.x), static_cast<double>(maxToSave.y) } }
    });
}

void RectRegionEditWindow::createDefaultRectRegion()
{
    CADacomb::GUID newGuid = CADacomb::GUID::random();
    enqueueCommand({
      {      "type",                        "CreateRectRegion" },
      {   "version",                                         1 },
      { "assetGuid",                        newGuid.toString() },
      {      "name",                              "RectRegion" },
      {       "min", std::vector<Polyglot::Node>{ -1.0, -1.0 } },
      {       "max",   std::vector<Polyglot::Node>{ 1.0, 1.0 } }
    });
    currentAssetGuid = newGuid;
    cachedRevision   = std::numeric_limits<size_t>::max();
    needsSync        = true;
}

void RectRegionEditWindow::render()
{
    if (!isOpen())
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(380.0f, 230.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Rect Region Editor"))
    {
        handleEscapeClose();

        if (currentAssetGuid.isEmpty())
        {
            ImGui::TextDisabled("No RectRegionAsset selected.");
            if (ImGui::Button("Create New Rect Region"))
            {
                createDefaultRectRegion();
            }
            ImGui::End();
            return;
        }

        ImGui::Text("Asset: %s", cachedName.c_str());
        ImGui::Separator();

        float minVal[2] = { cachedMin.x, cachedMin.y };
        float maxVal[2] = { cachedMax.x, cachedMax.y };
        bool  changed   = false;

        if (ImGui::DragFloat2("Local Min", minVal, 0.05f, -100000.0f, 100000.0f, "%.3f"))
        {
            cachedMin = glm::vec2(minVal[0], minVal[1]);
            changed   = true;
        }

        if (ImGui::DragFloat2("Local Max", maxVal, 0.05f, -100000.0f, 100000.0f, "%.3f"))
        {
            cachedMax = glm::vec2(maxVal[0], maxVal[1]);
            changed   = true;
        }

        glm::vec2 sizeVal = cachedMax - cachedMin;
        float     sz[2]   = { sizeVal.x, sizeVal.y };
        if (ImGui::DragFloat2("Size", sz, 0.05f, 0.001f, 100000.0f, "%.3f"))
        {
            glm::vec2 center = 0.5f * (cachedMin + cachedMax);
            glm::vec2 half   = 0.5f * glm::max(glm::vec2(sz[0], sz[1]), glm::vec2(0.001f));
            cachedMin        = center - half;
            cachedMax        = center + half;
            changed          = true;
        }

        if (changed)
        {
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitBounds();
            }
        }

        ImGui::Checkbox("Auto-apply", &autoApply);
        if (!autoApply)
        {
            ImGui::SameLine();
            ImGui::BeginDisabled(!hasUnsavedChanges);
            if (ImGui::Button("Apply"))
            {
                commitBounds();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("RectRegionEditWindow/TypeAndDescription")
{
    RectRegionEditWindow window;
    CHECK(window.getType() == "RectRegionEdit");
    CHECK(window.getDescription().find("UpdateRectRegion") != std::string::npos);
}
#endif
