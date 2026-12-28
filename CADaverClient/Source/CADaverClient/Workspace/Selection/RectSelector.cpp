#include "Workspace/Selection/Commands/SelectByRectCommand.h"

#include "Core/Database/Database.h"
#include "Workspace/Selection/Picking/AssetPicker.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"

SelectByRectCommand::SelectByRectCommand() {}

SelectByRectCommand::~SelectByRectCommand() {}

std::string SelectByRectCommand::getType() const
{
    return "SelectByRect";
}

int SelectByRectCommand::getVersion() const
{
    return 1;
}

std::string SelectByRectCommand::getDescription() const
{
    return "Command: SelectByRect\n"
           "Version: 1\n"
           "Purpose: Selects or deselects assets and sub-objects inside a 2D viewport rectangle.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SelectByRect\",\n"
           "  \"version\": 1,\n"
           "  \"viewProjection\": [<16 numbers, column-major>],\n"
           "  \"rectMin\": [ndcX, ndcY],\n"
           "  \"rectMax\": [ndcX, ndcY],\n"
           "  \"containment\": \"Include\" | \"Touch\",\n"
           "  \"visibility\": \"XRay\" | \"VisibleSurface\",\n"
           "  \"mode\": \"Replace\" | \"Add\" | \"Remove\"\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SelectByRect\",\n"
           "  \"version\": 1,\n"
           "  \"selectedCount\": <integer>\n"
           "}";
}

bool SelectByRectCommand::isReadOnly() const
{
    return false;
}

void SelectByRectCommand::setInput(const Polyglot::Node& node)
{
    nlohmann::json vpJson = node["viewProjection"].toJson();
    for (int col = 0; col < 4; col++)
    {
        for (int row = 0; row < 4; row++)
        {
            viewProjection[col][row] = vpJson.at(col * 4 + row).get<double>();
        }
    }

    nlohmann::json minJson = node["rectMin"].toJson();
    rectMin.x              = minJson.at(0).get<double>();
    rectMin.y              = minJson.at(1).get<double>();

    nlohmann::json maxJson = node["rectMax"].toJson();
    rectMax.x              = maxJson.at(0).get<double>();
    rectMax.y              = maxJson.at(1).get<double>();

    containment = node["containment"].asString();
    visibility  = node["visibility"].asString();
    mode        = node["mode"].asString();
}

Polyglot::Node SelectByRectCommand::execute(Database& database)
{
    if (mode != "Replace" && mode != "Add" && mode != "Remove")
    {
        return createErrorResponse("InvalidMode", "Invalid selection mode: " + mode);
    }

    RectSelectionContainment containmentMode = RectSelectionContainment::Include;
    if (containment == "Include")
    {
        containmentMode = RectSelectionContainment::Include;
    }
    else if (containment == "Touch")
    {
        containmentMode = RectSelectionContainment::Touch;
    }
    else
    {
        return createErrorResponse("InvalidContainment", "Invalid containment mode: " + containment);
    }

    RectSelectionVisibility visibilityMode = RectSelectionVisibility::XRay;
    if (visibility == "XRay")
    {
        visibilityMode = RectSelectionVisibility::XRay;
    }
    else if (visibility == "VisibleSurface")
    {
        visibilityMode = RectSelectionVisibility::VisibleSurface;
    }
    else
    {
        return createErrorResponse("InvalidVisibility", "Invalid visibility mode: " + visibility);
    }

    SelectionFrustum            frustum(viewProjection, rectMin, rectMax);
    AssetPicker                 picker;
    std::vector<SelectionEntry> entries = picker.pickFrustum(frustum, database.getProject(), containmentMode, visibilityMode);

    if (mode == "Replace")
    {
        database.getSelection().clear();
        for (const auto& entry : entries)
        {
            database.getSelection().addSelection(entry);
        }
    }
    else if (mode == "Add")
    {
        for (const auto& entry : entries)
        {
            database.getSelection().addSelection(entry);
        }
    }
    else
    {
        for (const auto& entry : entries)
        {
            database.getSelection().removeSelection(entry);
        }
    }

    return createResponse({
      { "selectedCount", entries.size() }
    });
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("SelectByRectCommand/IncludeTouchXRayAndVisibleSurface")
{
    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { // Tri 0 (front, z = 1.0, completely inside [-0.5, 0.5] NDC -> [-1.0, 1.0] world)
                      glm::dvec3(-0.6, -0.6, 1.0),
                      glm::dvec3(0.6, -0.6, 1.0),
                      glm::dvec3(0.0, 0.6, 1.0),
                      // Tri 1 (back, z = -1.0, completely behind Tri 0)
                      glm::dvec3(-0.3, -0.3, -1.0),
                      glm::dvec3(0.3, -0.3, -1.0),
                      glm::dvec3(0.0, 0.3, -1.0),
                      // Tri 2 (front, z = 1.0, partially outside rect on the right)
                      glm::dvec3(0.5, 0.0, 1.0),
                      glm::dvec3(1.6, 0.0, 1.0),
                      glm::dvec3(0.8, 0.5, 1.0)
    };
    tri->indices = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };

    auto asset = std::make_shared<TriangulationAsset>();
    asset->setTriangulation(std::move(tri));

    Database database;
    database.getProject().addAsset(asset);

    glm::dmat4 view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4 proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, 0.1, 20.0);
    proj[2][2]      = -1.0 / (20.0 - 0.1);
    proj[3][2]      = -0.1 / (20.0 - 0.1);
    glm::dmat4 vp   = proj * view;

    nlohmann::json vpJson = nlohmann::json::array();
    for (int col = 0; col < 4; col++)
    {
        for (int row = 0; row < 4; row++)
        {
            vpJson.push_back(vp[col][row]);
        }
    }

    SelectByRectCommand cmd;

    // 1. Include + XRay: Tri 0 and Tri 1 (Tri 2 is partially outside)
    cmd.setInput(Polyglot::Node({
      { "viewProjection",         vpJson },
      {        "rectMin", { -0.5, -0.5 } },
      {        "rectMax",   { 0.5, 0.5 } },
      {    "containment",      "Include" },
      {     "visibility",         "XRay" },
      {           "mode",      "Replace" }
    }));
    CHECK(cmd.execute(database)["type"].asString() == "SelectByRect");
    REQUIRE(database.getSelection().getEntries().size() == 1);
    auto triSel1 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(database.getSelection().getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel1 != nullptr);
    CHECK(triSel1->getIndices() == std::set<size_t>{ 0, 1 });

    // 2. Touch + XRay: Tri 0, Tri 1, and Tri 2
    cmd.setInput(Polyglot::Node({
      { "viewProjection",         vpJson },
      {        "rectMin", { -0.5, -0.5 } },
      {        "rectMax",   { 0.5, 0.5 } },
      {    "containment",        "Touch" },
      {     "visibility",         "XRay" },
      {           "mode",      "Replace" }
    }));
    CHECK(cmd.execute(database)["type"].asString() == "SelectByRect");
    auto triSel2 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(database.getSelection().getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel2 != nullptr);
    CHECK(triSel2->getIndices() == std::set<size_t>{ 0, 1, 2 });

    // 3. Include + VisibleSurface: only Tri 0 (Tri 1 is occluded by Tri 0, Tri 2 is partially outside)
    cmd.setInput(Polyglot::Node({
      { "viewProjection",           vpJson },
      {        "rectMin",   { -0.5, -0.5 } },
      {        "rectMax",     { 0.5, 0.5 } },
      {    "containment",        "Include" },
      {     "visibility", "VisibleSurface" },
      {           "mode",        "Replace" }
    }));
    CHECK(cmd.execute(database)["type"].asString() == "SelectByRect");
    auto triSel3 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(database.getSelection().getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel3 != nullptr);
    CHECK(triSel3->getIndices() == std::set<size_t>{ 0 });

    // 4. Touch + VisibleSurface: Tri 0 and Tri 2 (Tri 1 is occluded)
    cmd.setInput(Polyglot::Node({
      { "viewProjection",           vpJson },
      {        "rectMin",   { -0.5, -0.5 } },
      {        "rectMax",     { 0.5, 0.5 } },
      {    "containment",          "Touch" },
      {     "visibility", "VisibleSurface" },
      {           "mode",        "Replace" }
    }));
    CHECK(cmd.execute(database)["type"].asString() == "SelectByRect");
    auto triSel4 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(database.getSelection().getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel4 != nullptr);
    CHECK(triSel4->getIndices() == std::set<size_t>{ 0, 2 });
}
#endif
