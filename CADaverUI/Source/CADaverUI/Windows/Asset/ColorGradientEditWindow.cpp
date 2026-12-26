#include "Windows/Asset/ColorGradientEditWindow.h"

#include "Resources/Gradient/ColorGradientAsset.h"
#include "Resources/Gradient/GradientAsset.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <vector>

ColorGradientEditWindow::ColorGradientEditWindow() {}

ColorGradientEditWindow::~ColorGradientEditWindow() {}

std::string ColorGradientEditWindow::getType() const
{
    return "ColorGradientEdit";
}

std::string ColorGradientEditWindow::getDescription() const
{
    return "Window: ColorGradientEdit\n"
           "Title: Edit Color Gradient\n"
           "Purpose: Interactive editor for selecting, creating, and editing ColorGradientAsset color ramps with draggable stops, color space selection, interpolation modes, and presets.\n\n"
           "Parameters:\n"
           "  - Color Gradient: ComboBox selecting the active ColorGradientAsset in the project\n"
           "  - Gradient Bar: Interactive color ramp with checkerboard alpha preview and draggable stop markers (double-click to insert)\n"
           "  - Interpolation & Color Space: Curve mode and blending space (LinearRGB, sRGB, HSV, HSL, Oklab, Oklch)\n"
           "  - Stop Editor: Position control, RGBA ColorPicker, and presets\n\n"
           "Dispatched Commands: CreateColorGradient, GetColorGradient, UpdateColorGradient, GetAssetInfo, GetAssets";
}

void ColorGradientEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentAssetGuid  = targetGuid;
    cachedRevision    = std::numeric_limits<size_t>::max();
    draggingStopIndex = -1;
    hasUnsavedChanges = false;
    needsSync         = true;
}

void ColorGradientEditWindow::syncFromDatabase()
{
    if (!gatedDatabase || currentAssetGuid.isEmpty())
    {
        return;
    }

    Polyglot::Node infoRes = gatedDatabase->execute({
      {      "type",              "GetAssetInfo" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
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
    cachedGradient = CADacomb::Interpolation::ColorGradient();

    Polyglot::Node gradRes = gatedDatabase->execute({
      {      "type",          "GetColorGradient" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (gradRes.contains("type") && gradRes["type"].asString() == "GetColorGradient")
    {
        if (gradRes.contains("interpolation"))
        {
            cachedGradient.setInterpolation(static_cast<CADacomb::Interpolation::InterpolationCurve>(gradRes["interpolation"].asInt()));
        }
        if (gradRes.contains("colorSpace"))
        {
            cachedGradient.setColorSpace(static_cast<CADacomb::Interpolation::ColorInterpolation>(gradRes["colorSpace"].asInt()));
        }
        if (gradRes.contains("stops") && gradRes["stops"].isArray())
        {
            for (const Polyglot::Node& entry : gradRes["stops"].asArray())
            {
                cachedGradient.addStop(entry["position"].asDouble(), CADacomb::Interpolation::Color::fromJson(entry["color"].toJson()));
            }
        }
    }

    const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& stops = cachedGradient.getStops();
    if (stops.empty())
    {
        selectedStopIndex = 0;
    }
    else
    {
        selectedStopIndex = std::clamp(selectedStopIndex, 0, static_cast<int>(stops.size()) - 1);
    }

    hasUnsavedChanges = false;
    needsSync         = false;
}

void ColorGradientEditWindow::commitColorGradient()
{
    if (!gatedDatabase || !defer || currentAssetGuid.isEmpty())
    {
        return;
    }

    CADacomb::GUID                         guidToUpdate = currentAssetGuid;
    CADacomb::Interpolation::ColorGradient gradToSave   = cachedGradient;
    hasUnsavedChanges                                   = false;

    defer->defer(
      [this, guidToUpdate, gradToSave]()
      {
          std::vector<Polyglot::Node> stopsNode;
          stopsNode.reserve(gradToSave.getStops().size());
          for (const CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>& stop : gradToSave.getStops())
          {
              stopsNode.push_back(Polyglot::Node({
                { "position",                       stop.getPosition() },
                {    "color", Polyglot::Node(stop.getValue().toJson()) }
              }));
          }

          gatedDatabase->execute({
            {          "type",                                               "UpdateColorGradient" },
            {       "version",                                                                   1 },
            {     "assetGuid",                                             guidToUpdate.toString() },
            { "interpolation", GradientAsset::interpolationToString(gradToSave.getInterpolation()) },
            {    "colorSpace",  ColorGradientAsset::colorSpaceToString(gradToSave.getColorSpace()) },
            {         "stops",                                                           stopsNode }
          });
      });
}

void ColorGradientEditWindow::createDefaultColorGradient()
{
    if (!gatedDatabase || !defer)
    {
        return;
    }

    defer->defer(
      [this]()
      {
          nlohmann::json res =
            gatedDatabase
              ->execute({
                {          "type",                                                                                         "CreateColorGradient"                                  },
                {       "version",                                                                                                                                               1 },
                {          "name",                                                                                                                                 "ColorGradient" },
                { "interpolation",                                                                                                                                        "Linear" },
                {    "colorSpace",                                                                                                                                         "Oklab" },
                {         "stops",
                 std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color::fromHex("#1E3A8A").toJson()) } }),
                 Polyglot::Node({ { "position", 0.5 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color::fromHex("#10B981").toJson()) } }),
                 Polyglot::Node({ { "position", 1.0 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color::fromHex("#F59E0B").toJson()) } }) }                              }
          })
              .toJson();
          if (res.value("type", std::string()) == "CreateColorGradient" && res.contains("asset"))
          {
              currentAssetGuid  = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision    = std::numeric_limits<size_t>::max();
              selectedStopIndex = 0;
              needsSync         = true;
          }
      });
}

void ColorGradientEditWindow::replaceStop(size_t index, double newPosition, const CADacomb::Interpolation::Color& newColor)
{
    if (index >= cachedGradient.getStops().size())
    {
        return;
    }

    double clampedPos = std::clamp(newPosition, 0.0, 1.0);
    cachedGradient.removeStop(index);
    cachedGradient.addStop(clampedPos, newColor);

    const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& stops = cachedGradient.getStops();
    int                                                                                       best  = 0;
    double                                                                                    bestD = 1e9;
    for (size_t i = 0; i < stops.size(); i++)
    {
        double d = std::abs(stops[i].getPosition() - clampedPos);
        if (d < bestD)
        {
            bestD = d;
            best  = static_cast<int>(i);
        }
    }
    selectedStopIndex = best;
}

void ColorGradientEditWindow::applyPreset(int presetIndex)
{
    CADacomb::Interpolation::InterpolationCurve curve = cachedGradient.getInterpolation();
    CADacomb::Interpolation::ColorInterpolation space = cachedGradient.getColorSpace();
    cachedGradient                                    = CADacomb::Interpolation::ColorGradient();
    cachedGradient.setInterpolation(curve);
    cachedGradient.setColorSpace(space);

    if (presetIndex == 0)
    {
        cachedGradient.setColorSpace(CADacomb::Interpolation::ColorInterpolation::Oklab);
        cachedGradient.addStop(0.0, CADacomb::Interpolation::Color::fromHex("#0F172A"));
        cachedGradient.addStop(0.45, CADacomb::Interpolation::Color::fromHex("#0284C7"));
        cachedGradient.addStop(1.0, CADacomb::Interpolation::Color::fromHex("#A5F3FC"));
    }
    else if (presetIndex == 1)
    {
        cachedGradient.setColorSpace(CADacomb::Interpolation::ColorInterpolation::Oklab);
        cachedGradient.addStop(0.0, CADacomb::Interpolation::Color::fromHex("#180C2E"));
        cachedGradient.addStop(0.38, CADacomb::Interpolation::Color::fromHex("#B91C1C"));
        cachedGradient.addStop(0.75, CADacomb::Interpolation::Color::fromHex("#F97316"));
        cachedGradient.addStop(1.0, CADacomb::Interpolation::Color::fromHex("#FEF08A"));
    }
    else if (presetIndex == 2)
    {
        cachedGradient.setColorSpace(CADacomb::Interpolation::ColorInterpolation::Oklab);
        cachedGradient.addStop(0.0, CADacomb::Interpolation::Color::fromHex("#3B322C"));
        cachedGradient.addStop(0.45, CADacomb::Interpolation::Color::fromHex("#B8A99A"));
        cachedGradient.addStop(1.0, CADacomb::Interpolation::Color::fromHex("#F5EFE6"));
    }
    else if (presetIndex == 3)
    {
        cachedGradient.setColorSpace(CADacomb::Interpolation::ColorInterpolation::Oklch);
        cachedGradient.addStop(0.0, CADacomb::Interpolation::Color::fromHex("#EF4444"));
        cachedGradient.addStop(0.33, CADacomb::Interpolation::Color::fromHex("#22C55E"));
        cachedGradient.addStop(0.66, CADacomb::Interpolation::Color::fromHex("#3B82F6"));
        cachedGradient.addStop(1.0, CADacomb::Interpolation::Color::fromHex("#EC4899"));
    }

    selectedStopIndex = 0;
    hasUnsavedChanges = true;
    if (autoApply)
    {
        commitColorGradient();
    }
}

void ColorGradientEditWindow::renderGradientBar()
{
    const float barHeight   = 52.0f;
    const float trackHeight = 28.0f;
    const float sidePad     = 10.0f;

    ImVec2 avail       = ImGui::GetContentRegionAvail();
    float  totalWidth  = std::max(avail.x, 220.0f);
    float  totalHeight = barHeight + trackHeight;
    ImVec2 origin      = ImGui::GetCursorScreenPos();

    ImGui::InvisibleButton("##ColorGradientBar", ImVec2(totalWidth, totalHeight));
    bool isHovered = ImGui::IsItemHovered();
    bool isActive  = ImGui::IsItemActive();

    ImVec2 barMin(origin.x + sidePad, origin.y + 4.0f);
    ImVec2 barMax(origin.x + totalWidth - sidePad, origin.y + 4.0f + barHeight);
    float  barW = std::max(barMax.x - barMin.x, 1.0f);

    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const float cell = 8.0f;
    drawList->PushClipRect(barMin, barMax, true);
    for (float y = barMin.y; y < barMax.y; y += cell)
    {
        int row = static_cast<int>((y - barMin.y) / cell);
        for (float x = barMin.x; x < barMax.x; x += cell)
        {
            int   col  = static_cast<int>((x - barMin.x) / cell);
            ImU32 tile = ((row + col) % 2 == 0) ? IM_COL32(72, 74, 82, 255) : IM_COL32(48, 50, 56, 255);
            drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + cell, y + cell), tile);
        }
    }

    const int slices = 160;
    for (int i = 0; i < slices; i++)
    {
        double    t0 = static_cast<double>(i) / static_cast<double>(slices);
        double    t1 = static_cast<double>(i + 1) / static_cast<double>(slices);
        glm::vec4 c0 = cachedGradient.evaluate(t0).toSRGB();
        glm::vec4 c1 = cachedGradient.evaluate(t1).toSRGB();
        ImU32     u0 = ImGui::ColorConvertFloat4ToU32(ImVec4(c0.r, c0.g, c0.b, c0.a));
        ImU32     u1 = ImGui::ColorConvertFloat4ToU32(ImVec4(c1.r, c1.g, c1.b, c1.a));
        float     x0 = barMin.x + static_cast<float>(t0) * barW;
        float     x1 = barMin.x + static_cast<float>(t1) * barW;
        drawList->AddRectFilledMultiColor(ImVec2(x0, barMin.y), ImVec2(x1, barMax.y), u0, u1, u1, u0);
    }
    drawList->PopClipRect();
    drawList->AddRect(barMin, barMax, IM_COL32(95, 102, 118, 255), 3.0f, 0, 1.5f);

    const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& stops = cachedGradient.getStops();
    ImVec2                                                                                    mouse = ImGui::GetIO().MousePos;

    if (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        int   hitIndex = -1;
        float bestDist = 14.0f;
        for (size_t i = 0; i < stops.size(); i++)
        {
            float sx = barMin.x + static_cast<float>(stops[i].getPosition()) * barW;
            float sy = barMax.y + 12.0f;
            float dx = mouse.x - sx;
            float dy = mouse.y - sy;
            float d  = std::sqrt(dx * dx + dy * dy);
            if (d < bestDist)
            {
                bestDist = d;
                hitIndex = static_cast<int>(i);
            }
        }

        if (hitIndex >= 0)
        {
            selectedStopIndex = hitIndex;
            draggingStopIndex = hitIndex;
        }
        else if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            double                         newPos   = std::clamp(static_cast<double>((mouse.x - barMin.x) / barW), 0.0, 1.0);
            CADacomb::Interpolation::Color newColor = cachedGradient.evaluate(newPos);
            cachedGradient.addStop(newPos, newColor);

            const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& updated = cachedGradient.getStops();
            for (size_t i = 0; i < updated.size(); i++)
            {
                if (std::abs(updated[i].getPosition() - newPos) < 1e-9)
                {
                    selectedStopIndex = static_cast<int>(i);
                    break;
                }
            }
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitColorGradient();
            }
        }
    }

    if (draggingStopIndex >= 0)
    {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && isActive)
        {
            double                         newPos    = std::clamp(static_cast<double>((mouse.x - barMin.x) / barW), 0.0, 1.0);
            CADacomb::Interpolation::Color stopColor = cachedGradient.getStops()[static_cast<size_t>(draggingStopIndex)].getValue();
            replaceStop(static_cast<size_t>(draggingStopIndex), newPos, stopColor);
            draggingStopIndex = selectedStopIndex;
            hasUnsavedChanges = true;
        }
        else
        {
            draggingStopIndex = -1;
            if (autoApply && hasUnsavedChanges)
            {
                commitColorGradient();
            }
        }
    }

    const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& drawStops = cachedGradient.getStops();
    for (size_t i = 0; i < drawStops.size(); i++)
    {
        float     sx         = barMin.x + static_cast<float>(drawStops[i].getPosition()) * barW;
        bool      isSelected = (static_cast<int>(i) == selectedStopIndex);
        glm::vec4 srgb       = drawStops[i].getValue().toSRGB();
        ImU32     fillCol    = ImGui::ColorConvertFloat4ToU32(ImVec4(srgb.r, srgb.g, srgb.b, 1.0f));
        ImU32     borderCol  = isSelected ? IM_COL32(255, 210, 75, 255) : IM_COL32(190, 198, 212, 220);

        ImVec2 tip(sx, barMax.y + 1.0f);
        ImVec2 left(sx - 6.0f, barMax.y + 8.0f);
        ImVec2 right(sx + 6.0f, barMax.y + 8.0f);
        drawList->AddTriangleFilled(tip, right, left, borderCol);

        ImVec2 boxMin(sx - 6.5f, barMax.y + 8.0f);
        ImVec2 boxMax(sx + 6.5f, barMax.y + 21.0f);
        drawList->AddRectFilled(boxMin, boxMax, fillCol, 2.0f);
        drawList->AddRect(boxMin, boxMax, borderCol, 2.0f, 0, isSelected ? 2.0f : 1.0f);
    }
}

void ColorGradientEditWindow::renderControls()
{
    int curveIdx = static_cast<int>(cachedGradient.getInterpolation());
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::Combo("Curve", &curveIdx, "Step\0Linear\0Smoothstep\0Smootherstep\0EaseIn\0EaseOut\0EaseInOut\0MonotoneCubic\0CatmullRom\0"))
    {
        cachedGradient.setInterpolation(static_cast<CADacomb::Interpolation::InterpolationCurve>(curveIdx));
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitColorGradient();
        }
    }

    ImGui::SameLine();
    int spaceIdx = static_cast<int>(cachedGradient.getColorSpace());
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::Combo("Color Space", &spaceIdx, "LinearRGB\0sRGB\0HSV\0HSL\0Oklab\0Oklch\0"))
    {
        cachedGradient.setColorSpace(static_cast<CADacomb::Interpolation::ColorInterpolation>(spaceIdx));
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitColorGradient();
        }
    }

    ImGui::Spacing();
    ImGui::TextDisabled("Presets:");
    ImGui::SameLine();
    if (ImGui::SmallButton("Ocean"))
    {
        applyPreset(0);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Heat"))
    {
        applyPreset(1);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Bone"))
    {
        applyPreset(2);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Rainbow"))
    {
        applyPreset(3);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Reverse"))
    {
        CADacomb::Interpolation::ColorGradient reversed;
        reversed.setInterpolation(cachedGradient.getInterpolation());
        reversed.setColorSpace(cachedGradient.getColorSpace());
        for (const CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>& stop : cachedGradient.getStops())
        {
            reversed.addStop(1.0 - stop.getPosition(), stop.getValue());
        }
        cachedGradient    = reversed;
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitColorGradient();
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& stops = cachedGradient.getStops();
    ImGui::Text("Stops (%zu)  |  Double-click bar to add", stops.size());
    ImGui::Spacing();

    if (!stops.empty())
    {
        selectedStopIndex = std::clamp(selectedStopIndex, 0, static_cast<int>(stops.size()) - 1);
        float posVal      = static_cast<float>(stops[static_cast<size_t>(selectedStopIndex)].getPosition());

        ImGui::SetNextItemWidth(150.0f);
        if (ImGui::SliderFloat("Position", &posVal, 0.0f, 1.0f, "%.3f"))
        {
            CADacomb::Interpolation::Color stopColor = stops[static_cast<size_t>(selectedStopIndex)].getValue();
            replaceStop(static_cast<size_t>(selectedStopIndex), static_cast<double>(posVal), stopColor);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitColorGradient();
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("+ Add Stop", ImVec2(95.0f, 0.0f)))
        {
            double insertPos = 0.5;
            size_t idx       = static_cast<size_t>(selectedStopIndex);
            if (idx + 1 < stops.size())
            {
                insertPos = 0.5 * (stops[idx].getPosition() + stops[idx + 1].getPosition());
            }
            else if (idx > 0)
            {
                insertPos = 0.5 * (stops[idx - 1].getPosition() + stops[idx].getPosition());
            }
            cachedGradient.addStop(insertPos, cachedGradient.evaluate(insertPos));
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitColorGradient();
            }
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(stops.size() <= 1);
        if (ImGui::Button("Remove", ImVec2(75.0f, 0.0f)))
        {
            cachedGradient.removeStop(static_cast<size_t>(selectedStopIndex));
            selectedStopIndex = std::clamp(selectedStopIndex, 0, std::max(0, static_cast<int>(cachedGradient.getStops().size()) - 1));
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitColorGradient();
            }
        }
        ImGui::EndDisabled();

        ImGui::Spacing();
        const std::vector<CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>>& currentStops = cachedGradient.getStops();
        if (!currentStops.empty())
        {
            selectedStopIndex = std::clamp(selectedStopIndex, 0, static_cast<int>(currentStops.size()) - 1);
            glm::vec4 srgb    = currentStops[static_cast<size_t>(selectedStopIndex)].getValue().toSRGB();
            float     col[4]  = { srgb.r, srgb.g, srgb.b, srgb.a };

            ImGui::SetNextItemWidth(260.0f);
            if (ImGui::ColorPicker4("Stop Color", col, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreviewHalf | ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_DisplayHex))
            {
                double                         stopPos = currentStops[static_cast<size_t>(selectedStopIndex)].getPosition();
                CADacomb::Interpolation::Color updated = CADacomb::Interpolation::Color::fromSRGB(col[0], col[1], col[2], col[3]);
                replaceStop(static_cast<size_t>(selectedStopIndex), stopPos, updated);
                hasUnsavedChanges = true;
                if (autoApply)
                {
                    commitColorGradient();
                }
            }
        }
    }
}

void ColorGradientEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(540.0f, 560.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Edit Color Gradient", &openState))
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

        std::vector<nlohmann::json> gradients;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "ColorGradient")
            {
                gradients.push_back(asset);
            }
        }

        if (gradients.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No color gradients in project.");
            ImGui::Spacing();
            if (ImGui::Button("New Color Gradient", ImVec2(160.0f, 0.0f)))
            {
                createDefaultColorGradient();
            }
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < gradients.size(); i++)
        {
            if (CADacomb::GUID(gradients[i].at("assetGuid").get<std::string>()) == currentAssetGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx        = 0;
            currentAssetGuid = CADacomb::GUID(gradients[0].at("assetGuid").get<std::string>());
            cachedRevision   = std::numeric_limits<size_t>::max();
            needsSync        = true;
        }

        const nlohmann::json& activeAsset = gradients[static_cast<size_t>(activeIdx)];
        std::string           activeName  = activeAsset.at("name").get<std::string>();
        std::string           previewName = activeName.empty() ? "Untitled Color Gradient" : activeName;

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 115.0f);
        if (ImGui::BeginCombo("##ColorGradientSelect", previewName.c_str()))
        {
            for (const nlohmann::json& entry : gradients)
            {
                CADacomb::GUID guid       = CADacomb::GUID(entry.at("assetGuid").get<std::string>());
                std::string    name       = entry.at("name").get<std::string>();
                bool           isSelected = (guid == currentAssetGuid);
                std::string    label      = (name.empty() ? "Untitled Color Gradient" : name) + "##" + guid.toString();
                if (ImGui::Selectable(label.c_str(), isSelected))
                {
                    currentAssetGuid  = guid;
                    cachedRevision    = std::numeric_limits<size_t>::max();
                    draggingStopIndex = -1;
                    hasUnsavedChanges = false;
                    needsSync         = true;
                }
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        if (ImGui::Button("New", ImVec2(105.0f, 0.0f)))
        {
            createDefaultColorGradient();
        }

        syncFromDatabase();

        ImGui::Spacing();
        renderGradientBar();
        ImGui::Spacing();
        renderControls();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Checkbox("Auto-Apply", &autoApply);
        ImGui::SameLine();

        ImGui::BeginDisabled(!hasUnsavedChanges);
        if (ImGui::Button("Apply", ImVec2(90.0f, 0.0f)))
        {
            commitColorGradient();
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

TEST_CASE("ColorGradientEditWindow/TypeAndDescription")
{
    ColorGradientEditWindow window;
    CHECK(window.getType() == "ColorGradientEdit");
    CHECK(window.getDescription().find("Window: ColorGradientEdit") != std::string::npos);
    CHECK(window.getDescription().find("UpdateColorGradient") != std::string::npos);
}
#endif
