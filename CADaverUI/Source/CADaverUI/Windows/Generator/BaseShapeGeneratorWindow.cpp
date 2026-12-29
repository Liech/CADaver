#include "Windows/Generator/BaseShapeGeneratorWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>
#include <vector>

BaseShapeGeneratorWindow::BaseShapeGeneratorWindow() {}

BaseShapeGeneratorWindow::~BaseShapeGeneratorWindow() {}

std::string BaseShapeGeneratorWindow::getType() const
{
    return "BaseShapeGenerator";
}

std::string BaseShapeGeneratorWindow::getDescription() const
{
    return "Window: BaseShapeGenerator\n"
           "Title: Base Shape Generator\n"
           "Purpose: Configures parametric geometry options and generates a TriangulationAsset.\n\n"
           "Dispatched Commands: GenerateCube, GenerateBox, GeneratePyramid, GenerateCylinder, GenerateCone, GenerateFrustum, GenerateSphere, GenerateTorus, GenerateCapsule, GeneratePrism, "
           "GenerateOctahedron, GenerateCubeWithHole, GenerateLBracket, GenerateSteppedBlock, GeneratePlateWithHoles (async)";
}

void BaseShapeGeneratorWindow::startGenerate()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    static const std::vector<std::string> shapeIds = { "cube",    "box",   "pyramid",    "cylinder",     "cone",     "frustum",      "sphere",        "torus",
                                                       "capsule", "prism", "octahedron", "cubeWithHole", "lBracket", "steppedBlock", "plateWithHoles" };

    std::string    shapeId = shapeIds[static_cast<size_t>(selectedShapeIndex)];
    std::string    nameOut = assetName.empty() ? shapeId : assetName;
    Polyglot::Node command;

    if (shapeId == "cube")
    {
        command = {
            {      "type",                      "GenerateCube" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut }
        };
    }
    else if (shapeId == "box")
    {
        command = {
            {      "type",                       "GenerateBox" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {     "width",                               width },
            {     "depth",                               depth },
            {    "height",                              height }
        };
    }
    else if (shapeId == "pyramid")
    {
        command = {
            {      "type",                   "GeneratePyramid" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut }
        };
    }
    else if (shapeId == "cylinder")
    {
        command = {
            {      "type",                  "GenerateCylinder" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {  "segments",                            segments },
            {    "radius",                              radius },
            {    "height",                              height }
        };
    }
    else if (shapeId == "cone")
    {
        command = {
            {      "type",                      "GenerateCone" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {  "segments",                            segments },
            {    "radius",                              radius },
            {    "height",                              height }
        };
    }
    else if (shapeId == "frustum")
    {
        command = {
            {         "type",                   "GenerateFrustum" },
            {      "version",                                   1 },
            {    "assetGuid", CADacomb::GUID::random().toString() },
            {    "assetName",                             nameOut },
            {     "segments",                            segments },
            { "bottomRadius",                        bottomRadius },
            {    "topRadius",                           topRadius },
            {       "height",                              height }
        };
    }
    else if (shapeId == "sphere")
    {
        command = {
            {      "type",                    "GenerateSphere" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {  "segments",                            segments },
            {     "rings",                               rings },
            {    "radius",                              radius }
        };
    }
    else if (shapeId == "torus")
    {
        command = {
            {          "type",                     "GenerateTorus" },
            {       "version",                                   1 },
            {     "assetGuid", CADacomb::GUID::random().toString() },
            {     "assetName",                             nameOut },
            { "majorSegments",                       majorSegments },
            { "minorSegments",                       minorSegments },
            {   "majorRadius",                         majorRadius },
            {   "minorRadius",                         minorRadius }
        };
    }
    else if (shapeId == "capsule")
    {
        command = {
            {      "type",                   "GenerateCapsule" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {  "segments",                            segments },
            {     "rings",                               rings },
            {    "radius",                              radius },
            {    "height",                              height }
        };
    }
    else if (shapeId == "prism")
    {
        command = {
            {      "type",                     "GeneratePrism" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {     "sides",                               sides },
            {    "radius",                              radius },
            {    "height",                              height }
        };
    }
    else if (shapeId == "octahedron")
    {
        command = {
            {      "type",                "GenerateOctahedron" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {    "radius",                              radius }
        };
    }
    else if (shapeId == "cubeWithHole")
    {
        command = {
            {       "type",              "GenerateCubeWithHole" },
            {    "version",                                   1 },
            {  "assetGuid", CADacomb::GUID::random().toString() },
            {  "assetName",                             nameOut },
            {   "segments",                            segments },
            { "holeRadius",                          holeRadius }
        };
    }
    else if (shapeId == "lBracket")
    {
        command = {
            {      "type",                  "GenerateLBracket" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {    "length",                              length },
            {     "width",                               width },
            {    "height",                              height },
            { "thickness",                           thickness }
        };
    }
    else if (shapeId == "steppedBlock")
    {
        command = {
            {      "type",              "GenerateSteppedBlock" },
            {   "version",                                   1 },
            { "assetGuid", CADacomb::GUID::random().toString() },
            { "assetName",                             nameOut },
            {    "length",                              length },
            {     "width",                               width },
            {    "height",                              height }
        };
    }
    else
    {
        command = {
            {       "type",            "GeneratePlateWithHoles" },
            {    "version",                                   1 },
            {  "assetGuid", CADacomb::GUID::random().toString() },
            {  "assetName",                             nameOut },
            {   "segments",                            segments },
            {     "length",                              length },
            {      "width",                               width },
            {  "thickness",                           thickness },
            { "holeRadius",                          holeRadius }
        };
    }

    Windows* win = &getWindows();
    getDefer().defer([win, command]() { win->executeAsync(command); });
}

void BaseShapeGeneratorWindow::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    static const char* shapeLabels[] = { "Cube",    "Box",   "Pyramid",    "Cylinder",       "Cone",      "Frustum",       "Sphere",          "Torus",
                                         "Capsule", "Prism", "Octahedron", "Cube With Hole", "L-Bracket", "Stepped Block", "Plate With Holes" };

    static const std::vector<std::string> shapeIds = { "cube",    "box",   "pyramid",    "cylinder",     "cone",     "frustum",      "sphere",        "torus",
                                                       "capsule", "prism", "octahedron", "cubeWithHole", "lBracket", "steppedBlock", "plateWithHoles" };

    ImGui::SetNextWindowSize(ImVec2(420.0f, 380.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Base Shape Generator"))
    {
        handleEscapeClose();

        if (ImGui::Combo("Shape", &selectedShapeIndex, shapeLabels, 15))
        {
            assetName = shapeIds[static_cast<size_t>(selectedShapeIndex)];
        }

        char nameBuffer[128];
        std::strncpy(nameBuffer, assetName.c_str(), sizeof(nameBuffer) - 1);
        nameBuffer[sizeof(nameBuffer) - 1] = '\0';
        if (ImGui::InputText("Asset Name", nameBuffer, sizeof(nameBuffer)))
        {
            assetName = std::string(nameBuffer);
        }

        const std::string& shape = shapeIds[static_cast<size_t>(selectedShapeIndex)];
        if (shape == "box")
        {
            ImGui::InputFloat("Width", &width, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Depth", &depth, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "cylinder" || shape == "cone")
        {
            ImGui::InputInt("Segments", &segments);
            ImGui::InputFloat("Radius", &radius, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "frustum")
        {
            ImGui::InputInt("Segments", &segments);
            ImGui::InputFloat("Bottom Radius", &bottomRadius, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Top Radius", &topRadius, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "sphere")
        {
            ImGui::InputInt("Segments", &segments);
            ImGui::InputInt("Rings", &rings);
            ImGui::InputFloat("Radius", &radius, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "torus")
        {
            ImGui::InputInt("Major Segments", &majorSegments);
            ImGui::InputInt("Minor Segments", &minorSegments);
            ImGui::InputFloat("Major Radius", &majorRadius, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Minor Radius", &minorRadius, 0.05f, 0.5f, "%.3f");
        }
        else if (shape == "capsule")
        {
            ImGui::InputInt("Segments", &segments);
            ImGui::InputInt("Rings", &rings);
            ImGui::InputFloat("Radius", &radius, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "prism")
        {
            ImGui::InputInt("Sides", &sides);
            ImGui::InputFloat("Radius", &radius, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "octahedron")
        {
            ImGui::InputFloat("Radius", &radius, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "cubeWithHole")
        {
            ImGui::InputInt("Segments", &segments);
            ImGui::InputFloat("Hole Radius", &holeRadius, 0.05f, 0.1f, "%.3f");
        }
        else if (shape == "lBracket")
        {
            ImGui::InputFloat("Length", &length, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Width", &width, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Thickness", &thickness, 0.05f, 0.2f, "%.3f");
        }
        else if (shape == "steppedBlock")
        {
            ImGui::InputFloat("Length", &length, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Width", &width, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Height", &height, 0.1f, 1.0f, "%.3f");
        }
        else if (shape == "plateWithHoles")
        {
            ImGui::InputInt("Segments", &segments);
            ImGui::InputFloat("Length", &length, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Width", &width, 0.1f, 1.0f, "%.3f");
            ImGui::InputFloat("Thickness", &thickness, 0.05f, 0.2f, "%.3f");
            ImGui::InputFloat("Hole Radius", &holeRadius, 0.05f, 0.2f, "%.3f");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Generate Shape", ImVec2(160.0f, 0.0f)))
        {
            startGenerate();
            close();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("BaseShapeGeneratorWindow/InitialState")
{
    BaseShapeGeneratorWindow window;
    CHECK(window.getType() == "BaseShapeGenerator");
    CHECK_FALSE(window.getDescription().empty());
    CHECK_FALSE(window.isOpen());

    window.open();
    CHECK(window.isOpen());

    window.close();
    CHECK_FALSE(window.isOpen());
}
#endif
