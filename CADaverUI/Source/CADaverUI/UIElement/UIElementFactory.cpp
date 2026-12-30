#include "UIElement/UIElementFactory.h"

#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "UIElement/Menu/Create/BoxRegionMenuEntry.h"
#include "UIElement/Menu/Create/CollisionShapeMenuEntry.h"
#include "UIElement/Menu/Create/FunctionAssetMenuEntry.h"
#include "UIElement/Menu/Create/LandscapeMenuEntry.h"
#include "UIElement/Menu/Create/MaterialMenuEntry.h"
#include "UIElement/Menu/Create/RectRegionMenuEntry.h"
#include "UIElement/Menu/Create/RigidBodyMenuEntry.h"
#include "UIElement/Menu/Create/ScreenshotMenuEntry.h"
#include "UIElement/Menu/Edit/PreferencesMenuEntry.h"
#include "UIElement/Menu/Edit/RedoMenuEntry.h"
#include "UIElement/Menu/Edit/UndoMenuEntry.h"
#include "UIElement/Menu/File/BaseShapeMenuEntry.h"
#include "UIElement/Menu/File/LoadAssetMenuEntry.h"
#include "UIElement/Menu/File/LoadProjectMenuEntry.h"
#include "UIElement/Menu/File/NewProjectMenuEntry.h"
#include "UIElement/Menu/File/QuitMenuEntry.h"
#include "UIElement/Menu/File/SaveProjectMenuEntry.h"
#include "UIElement/Menu/Help/AboutMenuEntry.h"
#include "UIElement/Menu/Help/AssetsInfoMenuEntry.h"
#include "UIElement/Menu/Help/CommandsInfoMenuEntry.h"
#include "UIElement/Menu/Help/ConceptsInfoMenuEntry.h"
#include "UIElement/Menu/Help/WindowsInfoMenuEntry.h"
#include "UIElement/Radio/CameraModeRadioElement.h"
#include "UIElement/Radio/ColorThemeRadioElement.h"
#include "UIElement/Radio/CullModeRadioElement.h"
#include "UIElement/Radio/ProjectionRadioElement.h"
#include "UIElement/Radio/WireframeRadioElement.h"
#include "UIElement/UIElement.h"
#include "Windows/Windows.h"

#include <algorithm>

UIElementFactory::UIElementFactory() {}

UIElementFactory::~UIElementFactory() {}

void UIElementFactory::registerDefaults(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows, bool& quitRequested)
{
    registerElement("NewCube",
                    [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<BaseShapeMenuEntry>("cube", "NewCube", "Cube", "Create/Shape/Cube", gatedDatabase, undoStack, windows); });
    registerElement("NewBox", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<BaseShapeMenuEntry>("box", "NewBox", "Box", "Create/Shape/Box", gatedDatabase, undoStack, windows); });
    registerElement("NewPyramid",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("pyramid", "NewPyramid", "Pyramid", "Create/Shape/Pyramid", gatedDatabase, undoStack, windows); });
    registerElement("NewCylinder",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("cylinder", "NewCylinder", "Cylinder", "Create/Shape/Cylinder", gatedDatabase, undoStack, windows); });
    registerElement("NewCone",
                    [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<BaseShapeMenuEntry>("cone", "NewCone", "Cone", "Create/Shape/Cone", gatedDatabase, undoStack, windows); });
    registerElement("NewFrustum",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("frustum", "NewFrustum", "Frustum", "Create/Shape/Frustum", gatedDatabase, undoStack, windows); });
    registerElement("NewSphere",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("sphere", "NewSphere", "Sphere", "Create/Shape/Sphere", gatedDatabase, undoStack, windows); });
    registerElement("NewTorus",
                    [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<BaseShapeMenuEntry>("torus", "NewTorus", "Torus", "Create/Shape/Torus", gatedDatabase, undoStack, windows); });
    registerElement("NewCapsule",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("capsule", "NewCapsule", "Capsule", "Create/Shape/Capsule", gatedDatabase, undoStack, windows); });
    registerElement("NewPrism",
                    [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<BaseShapeMenuEntry>("prism", "NewPrism", "Prism", "Create/Shape/Prism", gatedDatabase, undoStack, windows); });
    registerElement("NewOctahedron",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("octahedron", "NewOctahedron", "Octahedron", "Create/Shape/Octahedron", gatedDatabase, undoStack, windows); });
    registerElement("NewCubeWithHole",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("cubeWithHole", "NewCubeWithHole", "Cube With Hole", "Create/Shape/Cube With Hole", gatedDatabase, undoStack, windows); });
    registerElement("NewLBracket",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("lBracket", "NewLBracket", "L-Bracket", "Create/Shape/L-Bracket", gatedDatabase, undoStack, windows); });
    registerElement("NewSteppedBlock",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("steppedBlock", "NewSteppedBlock", "Stepped Block", "Create/Shape/Stepped Block", gatedDatabase, undoStack, windows); });
    registerElement("NewPlateWithHoles",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("plateWithHoles", "NewPlateWithHoles", "Plate With Holes", "Create/Shape/Plate With Holes", gatedDatabase, undoStack, windows); });
    registerElement("NewShapeGenerator",
                    [&gatedDatabase, &undoStack, &windows]()
                    { return std::make_shared<BaseShapeMenuEntry>("", "NewShapeGenerator", "Shape Generator...", "Create/Shape/Shape Generator...", gatedDatabase, undoStack, windows); });
    registerElement("NewProject", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<NewProjectMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("LoadProject", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<LoadProjectMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("SaveProject", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<SaveProjectMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("LoadAsset", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<LoadAssetMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Preferences", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<PreferencesMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Quit", [&gatedDatabase, &undoStack, &windows, &quitRequested]() { return std::make_shared<QuitMenuEntry>(gatedDatabase, undoStack, windows, quitRequested); });
    registerElement("Undo", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<UndoMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Redo", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<RedoMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("FunctionAsset", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<FunctionAssetMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Landscape", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<LandscapeMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("BoxRegion", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<BoxRegionMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("RectRegion", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<RectRegionMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("CollisionShape", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CollisionShapeMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Material", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<MaterialMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("RigidBody", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<RigidBodyMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Screenshot", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ScreenshotMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("About", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<AboutMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Assets", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<AssetsInfoMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Commands", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CommandsInfoMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Concepts", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ConceptsInfoMenuEntry>(gatedDatabase, undoStack, windows); });
    registerElement("Windows", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<WindowsInfoMenuEntry>(gatedDatabase, undoStack, windows); });

    registerElement("Wireframe: Off", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<WireframeRadioElement>(0, gatedDatabase, undoStack, windows); });
    registerElement("Wireframe: Overlay", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<WireframeRadioElement>(1, gatedDatabase, undoStack, windows); });
    registerElement("Wireframe: Only", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<WireframeRadioElement>(2, gatedDatabase, undoStack, windows); });

    registerElement("Culling: None", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CullModeRadioElement>(0, gatedDatabase, undoStack, windows); });
    registerElement("Culling: Front", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CullModeRadioElement>(1, gatedDatabase, undoStack, windows); });
    registerElement("Culling: Back", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CullModeRadioElement>(2, gatedDatabase, undoStack, windows); });

    registerElement("Camera Type: Arcball", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CameraModeRadioElement>(0, gatedDatabase, undoStack, windows); });
    registerElement("Camera Type: Freecam", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<CameraModeRadioElement>(1, gatedDatabase, undoStack, windows); });

    registerElement("Projection: Perspective", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ProjectionRadioElement>(false, gatedDatabase, undoStack, windows); });
    registerElement("Projection: Orthogonal", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ProjectionRadioElement>(true, gatedDatabase, undoStack, windows); });

    registerElement("Color Theme: Dark", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ColorThemeRadioElement>(0, gatedDatabase, undoStack, windows); });
    registerElement("Color Theme: Light", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ColorThemeRadioElement>(1, gatedDatabase, undoStack, windows); });
    registerElement("Color Theme: Classic", [&gatedDatabase, &undoStack, &windows]() { return std::make_shared<ColorThemeRadioElement>(2, gatedDatabase, undoStack, windows); });
}

void UIElementFactory::registerElement(const std::string& type, std::function<std::shared_ptr<UIElement>()> creator)
{
    if (std::find(registeredOrder.begin(), registeredOrder.end(), type) == registeredOrder.end())
    {
        registeredOrder.push_back(type);
    }
    creators[type] = std::move(creator);
}

std::shared_ptr<UIElement> UIElementFactory::create(const std::string& type) const
{
    auto it = creators.find(type);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }
    return nullptr;
}

std::vector<std::shared_ptr<UIElement>> UIElementFactory::getAllElements() const
{
    std::vector<std::shared_ptr<UIElement>> elements;
    for (const auto& type : registeredOrder)
    {
        auto it = creators.find(type);
        if (it != creators.end() && it->second)
        {
            auto elem = it->second();
            if (elem)
            {
                elements.push_back(std::move(elem));
            }
        }
    }
    return elements;
}

std::vector<std::string> UIElementFactory::getRegisteredTypes() const
{
    return registeredOrder;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UIElementFactory/Defaults")
{
    GatedDatabase    db;
    UndoStack        us(db);
    Windows          windows;
    bool             quitFlag = false;
    UIElementFactory factory;
    factory.registerDefaults(db, us, windows, quitFlag);

    REQUIRE(factory.create("NewProject") != nullptr);
    REQUIRE(factory.create("LoadProject") != nullptr);
    REQUIRE(factory.create("SaveProject") != nullptr);
    REQUIRE(factory.create("LoadAsset") != nullptr);
    REQUIRE(factory.create("Preferences") != nullptr);
    REQUIRE(factory.create("Quit") != nullptr);
    REQUIRE(factory.create("Undo") != nullptr);
    REQUIRE(factory.create("Redo") != nullptr);
    REQUIRE(factory.create("FunctionAsset") != nullptr);
    REQUIRE(factory.create("Landscape") != nullptr);
    REQUIRE(factory.create("BoxRegion") != nullptr);
    REQUIRE(factory.create("RectRegion") != nullptr);
    REQUIRE(factory.create("CollisionShape") != nullptr);
    REQUIRE(factory.create("Material") != nullptr);
    REQUIRE(factory.create("RigidBody") != nullptr);
    REQUIRE(factory.create("Screenshot") != nullptr);
    REQUIRE(factory.create("About") != nullptr);
    REQUIRE(factory.create("Assets") != nullptr);
    REQUIRE(factory.create("Commands") != nullptr);
    REQUIRE(factory.create("Concepts") != nullptr);
    REQUIRE(factory.create("Windows") != nullptr);
    REQUIRE(factory.create("Wireframe: Overlay") != nullptr);
    REQUIRE(factory.create("Culling: Back") != nullptr);
    REQUIRE(factory.create("Camera Type: Freecam") != nullptr);
    REQUIRE(factory.create("Projection: Orthogonal") != nullptr);
    REQUIRE(factory.create("Color Theme: Light") != nullptr);
    REQUIRE(factory.create("NewCube") != nullptr);
    REQUIRE(factory.create("NewShapeGenerator") != nullptr);
    REQUIRE(factory.create("Unknown") == nullptr);
    REQUIRE(factory.getAllElements().size() == 50);
}
#endif
