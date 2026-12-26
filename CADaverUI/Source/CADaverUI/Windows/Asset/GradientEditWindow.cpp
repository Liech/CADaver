#include "Windows/Asset/GradientEditWindow.h"

#include "Resources/Gradient/GradientAsset.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <vector>

GradientEditWindow::GradientEditWindow() {}

GradientEditWindow::~GradientEditWindow() {}

std::string GradientEditWindow::getType() const
{
    return "GradientEdit";
}

std::string GradientEditWindow::getDescription() const
{
    return "Window: GradientEdit\n"
           "Title: Edit Gradient\n"
           "Purpose: Interactive 1D curve editor for selecting, creating, and editing GradientAsset scalar curves with draggable stops, interpolation modes, and presets.\n\n"
           "Parameters:\n"
           "  - Gradient: ComboBox selecting the active GradientAsset in the project\n"
           "  - Curve Canvas: Interactive 2D graph with draggable stops (double-click to insert)\n"
           "  - Interpolation: Curve mode (Step, Linear, Smoothstep, Smootherstep, EaseIn, EaseOut, EaseInOut, MonotoneCubic, CatmullRom)\n"
           "  - Stop Editor: Exact position and value controls, presets, and Y-axis range\n\n"
           "Dispatched Commands: CreateGradient, GetGradient, UpdateGradient, GetAssetInfo, GetAssets";
}

void GradientEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentAssetGuid  = targetGuid;
    cachedRevision    = std::numeric_limits<size_t>::max();
    draggingStopIndex = -1;
    hasUnsavedChanges = false;
    needsSync         = true;
}

void GradientEditWindow::syncFromDatabase()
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
    cachedGradient = CADacomb::Interpolation::Gradient();

    Polyglot::Node gradRes = gatedDatabase->execute({
      {      "type",               "GetGradient" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (gradRes.contains("type") && gradRes["type"].asString() == "GetGradient")
    {
        if (gradRes.contains("interpolation"))
        {
            cachedGradient.setInterpolation(static_cast<CADacomb::Interpolation::InterpolationCurve>(gradRes["interpolation"].asInt()));
        }
        if (gradRes.contains("stops") && gradRes["stops"].isArray())
        {
            for (const Polyglot::Node& entry : gradRes["stops"].asArray())
            {
                cachedGradient.addStop(entry["position"].asDouble(), entry["value"].asDouble());
            }
        }
    }

    const std::vector<CADacomb::Interpolation::GradientStop<double>>& stops = cachedGradient.getStops();
    if (stops.empty())
    {
        selectedStopIndex = 0;
    }
    else
    {
        selectedStopIndex = std::clamp(selectedStopIndex, 0, static_cast<int>(stops.size()) - 1);
    }

    if (needsSync)
    {
        fitViewRange();
    }
    hasUnsavedChanges = false;
    needsSync         = false;
}

void GradientEditWindow::commitGradient()
{
    if (!gatedDatabase || !defer || currentAssetGuid.isEmpty())
    {
        return;
    }

    CADacomb::GUID                    guidToUpdate = currentAssetGuid;
    CADacomb::Interpolation::Gradient gradToSave   = cachedGradient;
    hasUnsavedChanges                              = false;

    defer->defer(
      [this, guidToUpdate, gradToSave]()
      {
          std::vector<Polyglot::Node> stopsNode;
          stopsNode.reserve(gradToSave.getStops().size());
          for (const CADacomb::Interpolation::GradientStop<double>& stop : gradToSave.getStops())
          {
              stopsNode.push_back(Polyglot::Node({
                { "position", stop.getPosition() },
                {    "value",    stop.getValue() }
              }));
          }

          gatedDatabase->execute({
            {          "type",                                                    "UpdateGradient" },
            {       "version",                                                                   1 },
            {     "assetGuid",                                             guidToUpdate.toString() },
            { "interpolation", GradientAsset::interpolationToString(gradToSave.getInterpolation()) },
            {         "stops",                                                           stopsNode }
          });
      });
}

void GradientEditWindow::createDefaultGradient()
{
    if (!gatedDatabase || !defer)
    {
        return;
    }

    defer->defer(
      [this]()
      {
          nlohmann::json res = gatedDatabase
                                 ->execute({
                                   {          "type",    "CreateGradient"                                                     },
                                   {       "version",                                                                        1 },
                                   {          "name",                                                               "Gradient" },
                                   { "interpolation",                                                          "MonotoneCubic" },
                                   {         "stops",
                                    std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "value", 0.25 } }),
                                    Polyglot::Node({ { "position", 0.5 }, { "value", 0.85 } }),
                                    Polyglot::Node({ { "position", 1.0 }, { "value", 0.15 } }) }                              }
          })
                                 .toJson();
          if (res.value("type", std::string()) == "CreateGradient" && res.contains("asset"))
          {
              currentAssetGuid  = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision    = std::numeric_limits<size_t>::max();
              selectedStopIndex = 0;
              needsSync         = true;
          }
      });
}

void GradientEditWindow::fitViewRange()
{
    const std::vector<CADacomb::Interpolation::GradientStop<double>>& stops = cachedGradient.getStops();
    if (stops.empty())
    {
        viewMinY = 0.0;
        viewMaxY = 1.0;
        return;
    }

    double minVal = stops[0].getValue();
    double maxVal = stops[0].getValue();
    for (const CADacomb::Interpolation::GradientStop<double>& stop : stops)
    {
        minVal = std::min(minVal, stop.getValue());
        maxVal = std::max(maxVal, stop.getValue());
    }

    for (int i = 0; i <= 64; i++)
    {
        double sample = cachedGradient.evaluate(static_cast<double>(i) / 64.0);
        minVal        = std::min(minVal, sample);
        maxVal        = std::max(maxVal, sample);
    }

    double span = maxVal - minVal;
    if (span < 1e-4)
    {
        viewMinY = std::min(0.0, minVal - 0.5);
        viewMaxY = std::max(1.0, maxVal + 0.5);
    }
    else
    {
        double pad = span * 0.12;
        viewMinY   = std::min(0.0, minVal - pad);
        viewMaxY   = std::max(1.0, maxVal + pad);
        if (minVal > 0.5)
        {
            viewMinY = minVal - pad;
        }
        if (maxVal < 0.5)
        {
            viewMaxY = maxVal + pad;
        }
    }
}

void GradientEditWindow::replaceStop(size_t index, double newPosition, double newValue)
{
    if (index >= cachedGradient.getStops().size())
    {
        return;
    }

    double clampedPos = std::clamp(newPosition, 0.0, 1.0);
    cachedGradient.removeStop(index);
    cachedGradient.addStop(clampedPos, newValue);

    const std::vector<CADacomb::Interpolation::GradientStop<double>>& stops = cachedGradient.getStops();
    int                                                               best  = 0;
    double                                                            bestD = 1e9;
    for (size_t i = 0; i < stops.size(); i++)
    {
        double d = std::abs(stops[i].getPosition() - clampedPos) + std::abs(stops[i].getValue() - newValue) * 1e-3;
        if (d < bestD)
        {
            bestD = d;
            best  = static_cast<int>(i);
        }
    }
    selectedStopIndex = best;
}

void GradientEditWindow::applyPreset(int presetIndex)
{
    CADacomb::Interpolation::InterpolationCurve curve = cachedGradient.getInterpolation();
    cachedGradient                                    = CADacomb::Interpolation::Gradient();
    cachedGradient.setInterpolation(curve);

    if (presetIndex == 0)
    {
        cachedGradient.setInterpolation(CADacomb::Interpolation::InterpolationCurve::Linear);
        cachedGradient.addStop(0.0, 0.0);
        cachedGradient.addStop(1.0, 1.0);
    }
    else if (presetIndex == 1)
    {
        cachedGradient.setInterpolation(CADacomb::Interpolation::InterpolationCurve::MonotoneCubic);
        cachedGradient.addStop(0.0, 0.15);
        cachedGradient.addStop(0.35, 0.95);
        cachedGradient.addStop(0.7, 0.7);
        cachedGradient.addStop(1.0, 0.1);
    }
    else if (presetIndex == 2)
    {
        cachedGradient.setInterpolation(CADacomb::Interpolation::InterpolationCurve::Smoothstep);
        cachedGradient.addStop(0.0, 1.0);
        cachedGradient.addStop(0.6, 0.65);
        cachedGradient.addStop(1.0, 0.05);
    }
    else if (presetIndex == 3)
    {
        cachedGradient.setInterpolation(CADacomb::Interpolation::InterpolationCurve::Smoothstep);
        cachedGradient.addStop(0.0, 0.0);
        cachedGradient.addStop(0.5, 1.0);
        cachedGradient.addStop(1.0, 0.0);
    }

    selectedStopIndex = 0;
    fitViewRange();
    hasUnsavedChanges = true;
    if (autoApply)
    {
        commitGradient();
    }
}

void GradientEditWindow::renderCurveCanvas()
{
    const float canvasHeight = 230.0f;
    const float leftPad      = 42.0f;
    const float rightPad     = 14.0f;
    const float topPad       = 14.0f;
    const float bottomPad    = 24.0f;

    ImVec2 avail      = ImGui::GetContentRegionAvail();
    float  totalWidth = std::max(avail.x, 220.0f);
    ImVec2 origin     = ImGui::GetCursorScreenPos();
    ImVec2 boxMax(origin.x + totalWidth, origin.y + canvasHeight);

    ImGui::InvisibleButton("##GradientCurveCanvas", ImVec2(totalWidth, canvasHeight));
    bool isHovered = ImGui::IsItemHovered();
    bool isActive  = ImGui::IsItemActive();

    ImVec2 plotMin(origin.x + leftPad, origin.y + topPad);
    ImVec2 plotMax(boxMax.x - rightPad, boxMax.y - bottomPad);
    float  plotW = std::max(plotMax.x - plotMin.x, 1.0f);
    float  plotH = std::max(plotMax.y - plotMin.y, 1.0f);

    double safeSpan = std::max(viewMaxY - viewMinY, 1e-6);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(origin, boxMax, IM_COL32(22, 24, 30, 255), 6.0f);
    drawList->AddRect(origin, boxMax, IM_COL32(70, 76, 92, 255), 6.0f);
    drawList->AddRectFilled(plotMin, plotMax, IM_COL32(16, 18, 23, 255), 3.0f);

    const int gridSteps = 4;
    for (int i = 0; i <= gridSteps; i++)
    {
        float f = static_cast<float>(i) / static_cast<float>(gridSteps);
        float x = plotMin.x + f * plotW;
        float y = plotMax.y - f * plotH;

        drawList->AddLine(ImVec2(x, plotMin.y), ImVec2(x, plotMax.y), IM_COL32(48, 53, 66, 180));
        drawList->AddLine(ImVec2(plotMin.x, y), ImVec2(plotMax.x, y), IM_COL32(48, 53, 66, 180));

        char labelBuf[32];
        std::snprintf(labelBuf, sizeof(labelBuf), "%.2f", viewMinY + static_cast<double>(f) * safeSpan);
        drawList->AddText(ImVec2(origin.x + 4.0f, y - 7.0f), IM_COL32(150, 158, 175, 220), labelBuf);

        std::snprintf(labelBuf, sizeof(labelBuf), "%.2f", f);
        drawList->AddText(ImVec2(x - 11.0f, plotMax.y + 5.0f), IM_COL32(150, 158, 175, 220), labelBuf);
    }

    const int           sampleCount = 160;
    std::vector<ImVec2> curvePoints;
    curvePoints.reserve(static_cast<size_t>(sampleCount) + 1);

    for (int i = 0; i <= sampleCount; i++)
    {
        double t    = static_cast<double>(i) / static_cast<double>(sampleCount);
        double val  = cachedGradient.evaluate(t);
        float  norm = static_cast<float>((val - viewMinY) / safeSpan);
        float  px   = plotMin.x + static_cast<float>(t) * plotW;
        float  py   = plotMax.y - std::clamp(norm, -0.05f, 1.05f) * plotH;
        curvePoints.push_back(ImVec2(px, py));
    }

    drawList->PushClipRect(plotMin, plotMax, true);
    for (size_t i = 0; i + 1 < curvePoints.size(); i++)
    {
        ImVec2 p0 = curvePoints[i];
        ImVec2 p1 = curvePoints[i + 1];
        drawList->AddQuadFilled(p0, p1, ImVec2(p1.x, plotMax.y), ImVec2(p0.x, plotMax.y), IM_COL32(60, 175, 255, 42));
    }
    if (curvePoints.size() >= 2)
    {
        drawList->AddPolyline(curvePoints.data(), static_cast<int>(curvePoints.size()), IM_COL32(82, 200, 255, 255), ImDrawFlags_None, 2.5f);
    }
    drawList->PopClipRect();

    const std::vector<CADacomb::Interpolation::GradientStop<double>>& stops = cachedGradient.getStops();
    ImVec2                                                            mouse = ImGui::GetIO().MousePos;

    if (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        int   hitIndex = -1;
        float bestDist = 14.0f;
        for (size_t i = 0; i < stops.size(); i++)
        {
            float sx = plotMin.x + static_cast<float>(stops[i].getPosition()) * plotW;
            float sy = plotMax.y - static_cast<float>((stops[i].getValue() - viewMinY) / safeSpan) * plotH;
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
            double newPos = std::clamp(static_cast<double>((mouse.x - plotMin.x) / plotW), 0.0, 1.0);
            double newVal = viewMinY + std::clamp(static_cast<double>((plotMax.y - mouse.y) / plotH), 0.0, 1.0) * safeSpan;
            cachedGradient.addStop(newPos, newVal);

            const std::vector<CADacomb::Interpolation::GradientStop<double>>& updated = cachedGradient.getStops();
            for (size_t i = 0; i < updated.size(); i++)
            {
                if (std::abs(updated[i].getPosition() - newPos) < 1e-9 && std::abs(updated[i].getValue() - newVal) < 1e-9)
                {
                    selectedStopIndex = static_cast<int>(i);
                    break;
                }
            }
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitGradient();
            }
        }
    }

    if (draggingStopIndex >= 0)
    {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && isActive)
        {
            double newPos = std::clamp(static_cast<double>((mouse.x - plotMin.x) / plotW), 0.0, 1.0);
            double newVal = viewMinY + std::clamp(static_cast<double>((plotMax.y - mouse.y) / plotH), 0.0, 1.0) * safeSpan;
            replaceStop(static_cast<size_t>(draggingStopIndex), newPos, newVal);
            draggingStopIndex = selectedStopIndex;
            hasUnsavedChanges = true;
        }
        else
        {
            draggingStopIndex = -1;
            if (autoApply && hasUnsavedChanges)
            {
                commitGradient();
            }
        }
    }

    const std::vector<CADacomb::Interpolation::GradientStop<double>>& drawStops = cachedGradient.getStops();
    for (size_t i = 0; i < drawStops.size(); i++)
    {
        float sx         = plotMin.x + static_cast<float>(drawStops[i].getPosition()) * plotW;
        float sy         = plotMax.y - std::clamp(static_cast<float>((drawStops[i].getValue() - viewMinY) / safeSpan), 0.0f, 1.0f) * plotH;
        bool  isSelected = (static_cast<int>(i) == selectedStopIndex);

        drawList->AddLine(ImVec2(sx, sy), ImVec2(sx, plotMax.y), isSelected ? IM_COL32(255, 200, 70, 130) : IM_COL32(130, 145, 170, 75));
        float radius = isSelected ? 7.0f : 5.5f;
        drawList->AddCircleFilled(ImVec2(sx, sy), radius, isSelected ? IM_COL32(255, 205, 75, 255) : IM_COL32(230, 238, 250, 255));
        drawList->AddCircle(ImVec2(sx, sy), radius + 1.0f, IM_COL32(15, 18, 24, 255), 0, 1.5f);
    }

    if (isHovered && mouse.x >= plotMin.x && mouse.x <= plotMax.x && mouse.y >= plotMin.y && mouse.y <= plotMax.y)
    {
        double hoverT   = std::clamp(static_cast<double>((mouse.x - plotMin.x) / plotW), 0.0, 1.0);
        double hoverVal = cachedGradient.evaluate(hoverT);
        float  curveY   = plotMax.y - std::clamp(static_cast<float>((hoverVal - viewMinY) / safeSpan), 0.0f, 1.0f) * plotH;

        drawList->AddLine(ImVec2(mouse.x, plotMin.y), ImVec2(mouse.x, plotMax.y), IM_COL32(255, 255, 255, 45));
        drawList->AddCircleFilled(ImVec2(mouse.x, curveY), 3.5f, IM_COL32(255, 255, 255, 200));

        char readout[64];
        std::snprintf(readout, sizeof(readout), "t=%.3f  v=%.3f", hoverT, hoverVal);
        drawList->AddText(ImVec2(plotMax.x - 122.0f, plotMin.y + 4.0f), IM_COL32(210, 222, 240, 220), readout);
    }
}

void GradientEditWindow::renderControls()
{
    int curveIdx = static_cast<int>(cachedGradient.getInterpolation());
    ImGui::SetNextItemWidth(175.0f);
    if (ImGui::Combo("Interpolation", &curveIdx, "Step\0Linear\0Smoothstep\0Smootherstep\0EaseIn\0EaseOut\0EaseInOut\0MonotoneCubic\0CatmullRom\0"))
    {
        cachedGradient.setInterpolation(static_cast<CADacomb::Interpolation::InterpolationCurve>(curveIdx));
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitGradient();
        }
    }

    ImGui::SameLine();
    ImGui::TextDisabled("Y:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(62.0f);
    float minYf = static_cast<float>(viewMinY);
    if (ImGui::DragFloat("##MinY", &minYf, 0.05f, -1000.0f, static_cast<float>(viewMaxY) - 0.01f, "%.2f"))
    {
        viewMinY = static_cast<double>(minYf);
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(62.0f);
    float maxYf = static_cast<float>(viewMaxY);
    if (ImGui::DragFloat("##MaxY", &maxYf, 0.05f, static_cast<float>(viewMinY) + 0.01f, 1000.0f, "%.2f"))
    {
        viewMaxY = static_cast<double>(maxYf);
    }
    ImGui::SameLine();
    if (ImGui::Button("Fit"))
    {
        fitViewRange();
    }

    ImGui::Spacing();
    ImGui::TextDisabled("Presets:");
    ImGui::SameLine();
    if (ImGui::SmallButton("Linear"))
    {
        applyPreset(0);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Spine"))
    {
        applyPreset(1);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Taper"))
    {
        applyPreset(2);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Bell"))
    {
        applyPreset(3);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Flip"))
    {
        CADacomb::Interpolation::Gradient flipped;
        flipped.setInterpolation(cachedGradient.getInterpolation());
        for (const CADacomb::Interpolation::GradientStop<double>& stop : cachedGradient.getStops())
        {
            flipped.addStop(1.0 - stop.getPosition(), stop.getValue());
        }
        cachedGradient    = flipped;
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitGradient();
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const std::vector<CADacomb::Interpolation::GradientStop<double>>& stops = cachedGradient.getStops();
    ImGui::Text("Stops (%zu)  |  Double-click graph to add", stops.size());
    ImGui::Spacing();

    if (!stops.empty())
    {
        selectedStopIndex = std::clamp(selectedStopIndex, 0, static_cast<int>(stops.size()) - 1);
        float posVal      = static_cast<float>(stops[static_cast<size_t>(selectedStopIndex)].getPosition());
        float valVal      = static_cast<float>(stops[static_cast<size_t>(selectedStopIndex)].getValue());

        ImGui::SetNextItemWidth(135.0f);
        bool posChanged = ImGui::DragFloat("Position", &posVal, 0.005f, 0.0f, 1.0f, "%.3f");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(135.0f);
        bool valChanged = ImGui::DragFloat("Value", &valVal, 0.01f, -1000.0f, 1000.0f, "%.3f");

        if (posChanged || valChanged)
        {
            replaceStop(static_cast<size_t>(selectedStopIndex), static_cast<double>(posVal), static_cast<double>(valVal));
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitGradient();
            }
        }
    }

    if (ImGui::Button("+ Add Stop", ImVec2(105.0f, 0.0f)))
    {
        double insertPos = 0.5;
        if (!stops.empty())
        {
            size_t idx = static_cast<size_t>(std::clamp(selectedStopIndex, 0, static_cast<int>(stops.size()) - 1));
            if (idx + 1 < stops.size())
            {
                insertPos = 0.5 * (stops[idx].getPosition() + stops[idx + 1].getPosition());
            }
            else if (idx > 0)
            {
                insertPos = 0.5 * (stops[idx - 1].getPosition() + stops[idx].getPosition());
            }
        }
        double insertVal = cachedGradient.evaluate(insertPos);
        cachedGradient.addStop(insertPos, insertVal);
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitGradient();
        }
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(stops.size() <= 1);
    if (ImGui::Button("Remove Stop", ImVec2(110.0f, 0.0f)))
    {
        cachedGradient.removeStop(static_cast<size_t>(selectedStopIndex));
        selectedStopIndex = std::clamp(selectedStopIndex, 0, std::max(0, static_cast<int>(cachedGradient.getStops().size()) - 1));
        hasUnsavedChanges = true;
        if (autoApply)
        {
            commitGradient();
        }
    }
    ImGui::EndDisabled();
}

void GradientEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(540.0f, 470.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Edit Gradient", &openState))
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
            if (asset.at("type").get<std::string>() == "Gradient")
            {
                gradients.push_back(asset);
            }
        }

        if (gradients.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No gradients in project.");
            ImGui::Spacing();
            if (ImGui::Button("New Gradient", ImVec2(140.0f, 0.0f)))
            {
                createDefaultGradient();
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
        std::string           previewName = activeName.empty() ? "Untitled Gradient" : activeName;

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 115.0f);
        if (ImGui::BeginCombo("##GradientSelect", previewName.c_str()))
        {
            for (const nlohmann::json& entry : gradients)
            {
                CADacomb::GUID guid       = CADacomb::GUID(entry.at("assetGuid").get<std::string>());
                std::string    name       = entry.at("name").get<std::string>();
                bool           isSelected = (guid == currentAssetGuid);
                std::string    label      = (name.empty() ? "Untitled Gradient" : name) + "##" + guid.toString();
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
            createDefaultGradient();
        }

        syncFromDatabase();

        ImGui::Spacing();
        renderCurveCanvas();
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
            commitGradient();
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

TEST_CASE("GradientEditWindow/TypeAndDescription")
{
    GradientEditWindow window;
    CHECK(window.getType() == "GradientEdit");
    CHECK(window.getDescription().find("Window: GradientEdit") != std::string::npos);
    CHECK(window.getDescription().find("UpdateGradient") != std::string::npos);
}
#endif
