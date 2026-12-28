#include "CADaverClient/Workspace/Selection/RectSelector.h"

#include "CADaverClient/Workspace/Selection/Selection.h"
#include "Core/Database/Project.h"
#include "Workspace/Selection/Picking/AssetPicker.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"

RectSelector::RectSelector() {}

RectSelector::~RectSelector() {}

size_t RectSelector::select(const glm::dmat4&        viewProjection,
                            const glm::dvec2&        rectMin,
                            const glm::dvec2&        rectMax,
                            const Project&           project,
                            RectSelectionContainment containment,
                            RectSelectionVisibility  visibility,
                            SelectionMode            mode,
                            Selection&               selection) const
{
    SelectionFrustum            frustum(viewProjection, rectMin, rectMax);
    AssetPicker                 picker;
    std::vector<SelectionEntry> entries = picker.pickFrustum(frustum, project, containment, visibility);
    selection.apply(entries, mode);
    return entries.size();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("RectSelector/IncludeTouchXRayAndVisibleSurface")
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

    Project project;
    project.addAsset(asset);

    glm::dmat4 view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4 proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, 0.1, 20.0);
    proj[2][2]      = -1.0 / (20.0 - 0.1);
    proj[3][2]      = -0.1 / (20.0 - 0.1);
    glm::dmat4 vp   = proj * view;

    RectSelector selector;
    Selection    selection;
    glm::dvec2   rectMin(-0.5, -0.5);
    glm::dvec2   rectMax(0.5, 0.5);

    // 1. Include + XRay: Tri 0 and Tri 1 (Tri 2 is partially outside)
    CHECK(selector.select(vp, rectMin, rectMax, project, RectSelectionContainment::Include, RectSelectionVisibility::XRay, SelectionMode::Replace, selection) == 1u);
    REQUIRE(selection.getEntries().size() == 1);
    auto triSel1 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(selection.getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel1 != nullptr);
    CHECK(triSel1->getIndices() == std::set<size_t>{ 0, 1 });

    // 2. Touch + XRay: Tri 0, Tri 1, and Tri 2
    CHECK(selector.select(vp, rectMin, rectMax, project, RectSelectionContainment::Touch, RectSelectionVisibility::XRay, SelectionMode::Replace, selection) == 1u);
    auto triSel2 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(selection.getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel2 != nullptr);
    CHECK(triSel2->getIndices() == std::set<size_t>{ 0, 1, 2 });

    // 3. Include + VisibleSurface: only Tri 0 (Tri 1 is occluded by Tri 0, Tri 2 is partially outside)
    CHECK(selector.select(vp, rectMin, rectMax, project, RectSelectionContainment::Include, RectSelectionVisibility::VisibleSurface, SelectionMode::Replace, selection) == 1u);
    auto triSel3 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(selection.getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel3 != nullptr);
    CHECK(triSel3->getIndices() == std::set<size_t>{ 0 });

    // 4. Touch + VisibleSurface: Tri 0 and Tri 2 (Tri 1 is occluded)
    CHECK(selector.select(vp, rectMin, rectMax, project, RectSelectionContainment::Touch, RectSelectionVisibility::VisibleSurface, SelectionMode::Replace, selection) == 1u);
    auto triSel4 = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(selection.getEntries()[0].getSubObjects()[0]);
    REQUIRE(triSel4 != nullptr);
    CHECK(triSel4->getIndices() == std::set<size_t>{ 0, 2 });
}
#endif
