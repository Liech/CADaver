#include "Windows/Asset/ColorTableEditWindow.h"

#include "CADacomb/Math/Interpolation/ColorInterpolation.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <imgui.h>
#include <nlohmann/json.hpp>

ColorTableEditWindow::ColorTableEditWindow() {}

ColorTableEditWindow::~ColorTableEditWindow() {}

std::string ColorTableEditWindow::getType() const
{
    return "ColorTableEdit";
}

std::string ColorTableEditWindow::getDescription() const
{
    return "Window: ColorTableEdit\n"
           "Title: Edit Color Palette\n"
           "Purpose: Interactive editor for selecting, creating, and editing ColorTableResource palettes (up to 256 swatches, color picker, and gradient generator).\n\n"
           "Parameters:\n"
           "  - Palette: ComboBox selecting the active ColorTableResource in the project\n"
           "  - Swatch Grid: Clickable 16-column grid of indexed colors\n"
           "  - Color Picker: sRGB RGBA picker for the selected index\n"
           "  - Gradient Fill: Generates smooth color ramps between two colors across an index range\n\n"
           "Dispatched Commands: CreateColorTable, GetColorTable, UpdateColorTable, GetAssetInfo, RenameAsset, RemoveAsset";
}

void ColorTableEditWindow::setTarget(const CADacomb::GUID& targetTableGuid)
{
    currentTableGuid  = targetTableGuid;
    cachedRevision    = std::numeric_limits<size_t>::max();
    hasUnsavedChanges = false;
    needsSync         = true;
}

void ColorTableEditWindow::syncFromDatabase()
{
    if (!gatedDatabase || currentTableGuid.isEmpty())
    {
        return;
    }

    Polyglot::Node infoRes = gatedDatabase->execute({
      {      "type",              "GetAssetInfo" },
      {   "version",                           1 },
      { "assetGuid", currentTableGuid.toString() }
    });
    if (!infoRes.contains("type") || infoRes["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    size_t currentRevision = infoRes["revision"].asSize();
    if (!needsSync && currentRevision == cachedRevision)
    {
        return;
    }

    cachedName     = infoRes["assetName"].asString();
    cachedRevision = currentRevision;
    cachedColors.clear();

    Polyglot::Node tableRes = gatedDatabase->execute({
      {      "type",             "GetColorTable" },
      {   "version",                           1 },
      { "assetGuid", currentTableGuid.toString() }
    });
    if (tableRes.contains("type") && tableRes["type"].asString() == "GetColorTable" && tableRes.contains("colors") && tableRes["colors"].isArray())
    {
        const std::vector<Polyglot::Node>& colorsArr = tableRes["colors"].asArray();
        cachedColors.reserve(colorsArr.size());
        for (const Polyglot::Node& entry : colorsArr)
        {
            cachedColors.push_back(CADacomb::Interpolation::Color::fromJson(entry.toJson()));
        }
    }

    if (cachedColors.empty())
    {
        selectedIndex = 0;
    }
    else
    {
        selectedIndex = std::clamp(selectedIndex, 0, static_cast<int>(cachedColors.size()) - 1);
    }

    hasUnsavedChanges = false;
    needsSync         = false;
}

void ColorTableEditWindow::commitColors()
{
    if (!gatedDatabase || !defer || currentTableGuid.isEmpty())
    {
        return;
    }

    CADacomb::GUID                              tableToUpdate = currentTableGuid;
    std::vector<CADacomb::Interpolation::Color> colorsToSave  = cachedColors;
    hasUnsavedChanges                                         = false;

    defer->defer(
      [this, tableToUpdate, colorsToSave]()
      {
          std::vector<Polyglot::Node> colorsNode;
          colorsNode.reserve(colorsToSave.size());
          for (const CADacomb::Interpolation::Color& c : colorsToSave)
          {
              colorsNode.push_back(Polyglot::Node(c.toJson()));
          }

          gatedDatabase->execute({
            {      "type",       "UpdateColorTable" },
            {   "version",                        1 },
            { "assetGuid", tableToUpdate.toString() },
            {    "colors",               colorsNode }
          });
      });
}

void ColorTableEditWindow::createDefaultPalette()
{
    if (!gatedDatabase || !defer)
    {
        return;
    }

    defer->defer(
      [this]()
      {
          std::vector<Polyglot::Node> defaultColors;
          defaultColors.reserve(16);
          defaultColors.push_back(Polyglot::Node(CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f).toJson()));
          for (int i = 1; i < 16; i++)
          {
              double                         t = static_cast<double>(i - 1) / 14.0;
              CADacomb::Interpolation::Color c = CADacomb::Interpolation::Color::fromSpace(glm::dvec4(t * 330.0, 0.75, 0.9, 1.0), CADacomb::Interpolation::ColorInterpolation::HSV);
              defaultColors.push_back(Polyglot::Node(c.toJson()));
          }

          nlohmann::json res = gatedDatabase
                                 ->execute({
                                   {    "type", "CreateColorTable" },
                                   { "version",                  1 },
                                   {    "name",    "Color Palette" },
                                   {  "colors",      defaultColors }
          })
                                 .toJson();
          if (res.value("type", std::string()) == "CreateColorTable" && res.contains("asset"))
          {
              currentTableGuid = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision   = std::numeric_limits<size_t>::max();
              selectedIndex    = 1;
              needsSync        = true;
          }
      });
}

void ColorTableEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(560.0f, 640.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Edit Color Palette", &openState))
    {
        handleEscapeClose();

        nlohmann::json assetsJson = gatedDatabase
                                      ->execute({
                                        {    "type", "GetAssets" },
                                        { "version",           1 }
        })
                                      .toJson();
        if (assetsJson.value("type", std::string()) != "GetAssets")
        {
            ImGui::End();
            return;
        }

        std::vector<nlohmann::json> tables;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "ColorTableResource")
            {
                tables.push_back(asset);
            }
        }

        if (tables.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No color palettes in project.");
            ImGui::Spacing();
            if (ImGui::Button("New Palette", ImVec2(140.0f, 0.0f)))
            {
                createDefaultPalette();
            }
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < tables.size(); i++)
        {
            if (CADacomb::GUID(tables[i].at("assetGuid").get<std::string>()) == currentTableGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx        = 0;
            currentTableGuid = CADacomb::GUID(tables[0].at("assetGuid").get<std::string>());
            cachedRevision   = std::numeric_limits<size_t>::max();
            needsSync        = true;
        }

        const nlohmann::json& activeTable = tables[static_cast<size_t>(activeIdx)];
        std::string           activeName  = activeTable.at("name").get<std::string>();
        std::string           previewName = activeName.empty() ? "Untitled Palette" : activeName;

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 165.0f);
        if (ImGui::BeginCombo("##PaletteSelect", previewName.c_str()))
        {
            for (const nlohmann::json& table : tables)
            {
                CADacomb::GUID guid       = CADacomb::GUID(table.at("assetGuid").get<std::string>());
                std::string    name       = table.at("name").get<std::string>();
                bool           isSelected = (guid == currentTableGuid);
                std::string    label      = (name.empty() ? "Untitled Palette" : name) + "##" + guid.toString();
                if (ImGui::Selectable(label.c_str(), isSelected))
                {
                    currentTableGuid  = guid;
                    cachedRevision    = std::numeric_limits<size_t>::max();
                    hasUnsavedChanges = false;
                    needsSync         = true;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        if (ImGui::Button("New", ImVec2(72.0f, 0.0f)))
        {
            createDefaultPalette();
        }
        ImGui::SameLine();
        if (ImGui::Button("Delete", ImVec2(72.0f, 0.0f)))
        {
            CADacomb::GUID toDelete = currentTableGuid;
            defer->defer(
              [this, toDelete]()
              {
                  gatedDatabase->execute({
                    {      "type",       "RemoveAsset" },
                    {   "version",                   1 },
                    { "assetGuid", toDelete.toString() }
                  });
              });
            currentTableGuid = CADacomb::GUID();
            cachedRevision   = std::numeric_limits<size_t>::max();
            needsSync        = true;
        }

        syncFromDatabase();

        char nameBuf[128];
        std::strncpy(nameBuf, cachedName.c_str(), sizeof(nameBuf));
        nameBuf[sizeof(nameBuf) - 1] = '\0';
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 90.0f);
        if (ImGui::InputText("##PaletteName", nameBuf, sizeof(nameBuf)))
        {
            cachedName = nameBuf;
        }
        ImGui::SameLine();
        if (ImGui::Button("Rename", ImVec2(80.0f, 0.0f)))
        {
            CADacomb::GUID toRename = currentTableGuid;
            std::string    newName  = cachedName;
            defer->defer(
              [this, toRename, newName]()
              {
                  gatedDatabase->execute({
                    {    "type",       "RenameAsset" },
                    { "version",                   1 },
                    {   "asset", toRename.toString() },
                    {    "name",             newName }
                  });
              });
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Swatch grid (16 columns, MagicaVoxel style)
        ImGui::Text("Swatches (%zu / 256)", cachedColors.size());
        ImGui::SameLine();
        if (ImGui::SmallButton("+ Add") && cachedColors.size() < 256)
        {
            cachedColors.push_back(CADacomb::Interpolation::Color::fromSRGB(0.8f, 0.8f, 0.8f, 1.0f));
            selectedIndex     = static_cast<int>(cachedColors.size()) - 1;
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitColors();
            }
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("- Remove Last") && cachedColors.size() > 1)
        {
            cachedColors.pop_back();
            selectedIndex     = std::min(selectedIndex, static_cast<int>(cachedColors.size()) - 1);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitColors();
            }
        }
        if (cachedColors.size() < 256)
        {
            ImGui::SameLine();
            if (ImGui::SmallButton("Fill to 256"))
            {
                while (cachedColors.size() < 256)
                {
                    cachedColors.push_back(CADacomb::Interpolation::Color::fromSRGB(0.75f, 0.75f, 0.75f, 1.0f));
                }
                hasUnsavedChanges = true;
                if (autoApply)
                {
                    commitColors();
                }
            }
        }

        ImGui::BeginChild("##SwatchGrid", ImVec2(0.0f, 220.0f), ImGuiChildFlags_Borders);
        const int   columns    = 16;
        const float swatchSize = 24.0f;
        const float spacing    = 3.0f;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing, spacing));

        for (size_t i = 0; i < cachedColors.size(); i++)
        {
            if (i % static_cast<size_t>(columns) != 0)
            {
                ImGui::SameLine();
            }

            glm::vec4 srgb = cachedColors[i].toSRGB();
            ImVec4    col(srgb.r, srgb.g, srgb.b, i == 0 ? 0.35f : srgb.a);

            ImGui::PushID(static_cast<int>(i));
            bool isSelected = (static_cast<int>(i) == selectedIndex);
            if (isSelected)
            {
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 0.85f, 0.1f, 1.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2.5f);
            }

            if (ImGui::ColorButton("##Swatch", col, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_AlphaPreviewHalf, ImVec2(swatchSize, swatchSize)))
            {
                selectedIndex = static_cast<int>(i);
            }

            if (isSelected)
            {
                ImGui::PopStyleVar();
                ImGui::PopStyleColor();
            }

            if (ImGui::IsItemHovered())
            {
                int r8 = static_cast<int>(std::clamp(std::round(srgb.r * 255.0f), 0.0f, 255.0f));
                int g8 = static_cast<int>(std::clamp(std::round(srgb.g * 255.0f), 0.0f, 255.0f));
                int b8 = static_cast<int>(std::clamp(std::round(srgb.b * 255.0f), 0.0f, 255.0f));
                int a8 = static_cast<int>(std::clamp(std::round(srgb.a * 255.0f), 0.0f, 255.0f));
                if (i == 0)
                {
                    ImGui::SetTooltip("[0] Empty / Air");
                }
                else
                {
                    ImGui::SetTooltip("[%zu] #%02X%02X%02X (A=%d)", i, r8, g8, b8, a8);
                }
            }

            ImGui::PopID();
        }

        ImGui::PopStyleVar();
        ImGui::EndChild();

        ImGui::Spacing();

        // Selected swatch color editor
        if (!cachedColors.empty() && selectedIndex >= 0 && selectedIndex < static_cast<int>(cachedColors.size()))
        {
            if (selectedIndex == 0)
            {
                ImGui::TextDisabled("Index 0 represents empty voxels (air).");
            }
            else
            {
                glm::vec4 srgb    = cachedColors[static_cast<size_t>(selectedIndex)].toSRGB();
                float     rgba[4] = { srgb.r, srgb.g, srgb.b, srgb.a };
                char      pickerLabel[64];
                std::snprintf(pickerLabel, sizeof(pickerLabel), "Color [%d]", selectedIndex);
                if (ImGui::ColorEdit4(pickerLabel, rgba, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_DisplayHex))
                {
                    cachedColors[static_cast<size_t>(selectedIndex)] = CADacomb::Interpolation::Color::fromSRGB(rgba[0], rgba[1], rgba[2], rgba[3]);
                    hasUnsavedChanges                                = true;
                }
                if (autoApply && ImGui::IsItemDeactivatedAfterEdit())
                {
                    commitColors();
                }
            }
        }

        ImGui::Spacing();

        // Gradient generator
        if (ImGui::CollapsingHeader("Gradient Generator"))
        {
            int maxIdx       = cachedColors.empty() ? 0 : static_cast<int>(cachedColors.size()) - 1;
            gradientStartIdx = std::clamp(gradientStartIdx, 1, std::max(1, maxIdx));
            gradientEndIdx   = std::clamp(gradientEndIdx, 1, std::max(1, maxIdx));

            ImGui::ColorEdit4("Start Color", gradientStartSrgb, ImGuiColorEditFlags_AlphaBar);
            ImGui::ColorEdit4("End Color", gradientEndSrgb, ImGuiColorEditFlags_AlphaBar);
            ImGui::SetNextItemWidth(100.0f);
            ImGui::InputInt("From Index", &gradientStartIdx);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(100.0f);
            ImGui::InputInt("To Index", &gradientEndIdx);
            gradientStartIdx = std::clamp(gradientStartIdx, 1, std::max(1, maxIdx));
            gradientEndIdx   = std::clamp(gradientEndIdx, 1, std::max(1, maxIdx));

            ImGui::SetNextItemWidth(160.0f);
            ImGui::Combo("Color Space", &gradientSpaceIdx, "Oklab\0Oklch\0sRGB\0HSV\0LinearRGB\0");
            ImGui::SameLine();
            if (ImGui::Button("Apply Gradient", ImVec2(130.0f, 0.0f)) && !cachedColors.empty())
            {
                CADacomb::Interpolation::ColorInterpolation space = CADacomb::Interpolation::ColorInterpolation::Oklab;
                if (gradientSpaceIdx == 1)
                {
                    space = CADacomb::Interpolation::ColorInterpolation::Oklch;
                }
                else if (gradientSpaceIdx == 2)
                {
                    space = CADacomb::Interpolation::ColorInterpolation::SRGB;
                }
                else if (gradientSpaceIdx == 3)
                {
                    space = CADacomb::Interpolation::ColorInterpolation::HSV;
                }
                else if (gradientSpaceIdx == 4)
                {
                    space = CADacomb::Interpolation::ColorInterpolation::LinearRGB;
                }

                CADacomb::Interpolation::Color fromColor = CADacomb::Interpolation::Color::fromSRGB(gradientStartSrgb[0], gradientStartSrgb[1], gradientStartSrgb[2], gradientStartSrgb[3]);
                CADacomb::Interpolation::Color toColor   = CADacomb::Interpolation::Color::fromSRGB(gradientEndSrgb[0], gradientEndSrgb[1], gradientEndSrgb[2], gradientEndSrgb[3]);

                int lo   = std::min(gradientStartIdx, gradientEndIdx);
                int hi   = std::max(gradientStartIdx, gradientEndIdx);
                int span = hi - lo;
                for (int idx = lo; idx <= hi && idx < static_cast<int>(cachedColors.size()); idx++)
                {
                    double t                               = (span > 0) ? (static_cast<double>(idx - lo) / static_cast<double>(span)) : 0.0;
                    cachedColors[static_cast<size_t>(idx)] = CADacomb::Interpolation::Color::mix(fromColor, toColor, t, space);
                }
                hasUnsavedChanges = true;
                if (autoApply)
                {
                    commitColors();
                }
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Checkbox("Auto-Apply", &autoApply);
        ImGui::SameLine();

        ImGui::BeginDisabled(!hasUnsavedChanges);
        if (ImGui::Button("Apply", ImVec2(90.0f, 0.0f)))
        {
            commitColors();
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(90.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ColorTableEditWindow/TypeAndDescription")
{
    ColorTableEditWindow window;
    CHECK(window.getType() == "ColorTableEdit");
    CHECK(window.getDescription().find("Window: ColorTableEdit") != std::string::npos);
    CHECK(window.getDescription().find("UpdateColorTable") != std::string::npos);
}
#endif
