#include "UIElement/Menu/File/BaseShapeMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

BaseShapeMenuEntry::BaseShapeMenuEntry(const std::string& shapeId,
                                       const std::string& typeName,
                                       const std::string& label,
                                       const std::string& menuPath,
                                       GatedDatabase&     gatedDatabase,
                                       UndoStack&         undoStack,
                                       Windows&           windows)
  : MenuEntry(label, menuPath, "", gatedDatabase, undoStack, windows)
  , shapeId(shapeId)
  , typeName(typeName)
{
}

BaseShapeMenuEntry::~BaseShapeMenuEntry() {}

std::string BaseShapeMenuEntry::getType() const
{
    return typeName;
}

std::string BaseShapeMenuEntry::getDescription() const
{
    if (shapeId.empty())
    {
        return "Menu: " + getPath() + "\nOpens the Base Shape Generator dialog.";
    }
    return "Menu: " + getPath() + "\nGenerates a new " + getLabel() + " triangulation asset.";
}

void BaseShapeMenuEntry::click()
{
    if (shapeId.empty())
    {
        windows.open("BaseShapeGenerator");
        return;
    }

    Polyglot::Node command;
    if (shapeId == "cube")
    {
        command = {
            {      "type", "GenerateCube" },
            {   "version",              1 },
            { "assetName",         "cube" }
        };
    }
    else if (shapeId == "box")
    {
        command = {
            {      "type", "GenerateBox" },
            {   "version",             1 },
            { "assetName",         "box" },
            {     "width",           1.0 },
            {     "depth",           1.0 },
            {    "height",           1.0 }
        };
    }
    else if (shapeId == "pyramid")
    {
        command = {
            {      "type", "GeneratePyramid" },
            {   "version",                 1 },
            { "assetName",         "pyramid" }
        };
    }
    else if (shapeId == "cylinder")
    {
        command = {
            {      "type", "GenerateCylinder" },
            {   "version",                  1 },
            { "assetName",         "cylinder" },
            {  "segments",                 32 },
            {    "radius",                0.5 },
            {    "height",                1.0 }
        };
    }
    else if (shapeId == "cone")
    {
        command = {
            {      "type", "GenerateCone" },
            {   "version",              1 },
            { "assetName",         "cone" },
            {  "segments",             32 },
            {    "radius",            0.5 },
            {    "height",            1.0 }
        };
    }
    else if (shapeId == "frustum")
    {
        command = {
            {         "type", "GenerateFrustum" },
            {      "version",                 1 },
            {    "assetName",         "frustum" },
            {     "segments",                32 },
            { "bottomRadius",               1.0 },
            {    "topRadius",               0.5 },
            {       "height",               1.0 }
        };
    }
    else if (shapeId == "sphere")
    {
        command = {
            {      "type", "GenerateSphere" },
            {   "version",                1 },
            { "assetName",         "sphere" },
            {  "segments",               32 },
            {     "rings",               16 },
            {    "radius",              0.5 }
        };
    }
    else if (shapeId == "torus")
    {
        command = {
            {          "type", "GenerateTorus" },
            {       "version",               1 },
            {     "assetName",         "torus" },
            { "majorSegments",              32 },
            { "minorSegments",              16 },
            {   "majorRadius",             1.0 },
            {   "minorRadius",            0.25 }
        };
    }
    else if (shapeId == "capsule")
    {
        command = {
            {      "type", "GenerateCapsule" },
            {   "version",                 1 },
            { "assetName",         "capsule" },
            {  "segments",                32 },
            {     "rings",                16 },
            {    "radius",               0.5 },
            {    "height",               1.0 }
        };
    }
    else if (shapeId == "prism")
    {
        command = {
            {      "type", "GeneratePrism" },
            {   "version",               1 },
            { "assetName",         "prism" },
            {     "sides",               6 },
            {    "radius",             0.5 },
            {    "height",             1.0 }
        };
    }
    else if (shapeId == "octahedron")
    {
        command = {
            {      "type", "GenerateOctahedron" },
            {   "version",                    1 },
            { "assetName",         "octahedron" },
            {    "radius",                  0.5 }
        };
    }
    else if (shapeId == "cubeWithHole")
    {
        command = {
            {       "type", "GenerateCubeWithHole" },
            {    "version",                      1 },
            {  "assetName",         "cubeWithHole" },
            {   "segments",                     32 },
            { "holeRadius",                    0.3 }
        };
    }
    else if (shapeId == "lBracket")
    {
        command = {
            {      "type", "GenerateLBracket" },
            {   "version",                  1 },
            { "assetName",         "lBracket" },
            {    "length",                2.0 },
            {     "width",                1.0 },
            {    "height",                1.0 },
            { "thickness",                0.3 }
        };
    }
    else if (shapeId == "steppedBlock")
    {
        command = {
            {      "type", "GenerateSteppedBlock" },
            {   "version",                      1 },
            { "assetName",         "steppedBlock" },
            {    "length",                    2.0 },
            {     "width",                    1.0 },
            {    "height",                    1.0 }
        };
    }
    else
    {
        command = {
            {       "type", "GeneratePlateWithHoles" },
            {    "version",                        1 },
            {  "assetName",         "plateWithHoles" },
            {   "segments",                       32 },
            {     "length",                      2.0 },
            {      "width",                      1.0 },
            {  "thickness",                      0.3 },
            { "holeRadius",                      0.3 }
        };
    }
    command["assetGuid"] = CADacomb::GUID::random().toString();
    windows.executeAsync(command);
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("BaseShapeMenuEntry/DialogEntryClick")
{
    GatedDatabase      db;
    UndoStack          us(db);
    Windows            windows;
    BaseShapeMenuEntry entry("", "NewShapeGenerator", "Shape Generator...", "File/New/Shape Generator...", db, us, windows);

    REQUIRE(entry.getType() == "NewShapeGenerator");
    REQUIRE(entry.getLabel() == "Shape Generator...");
    REQUIRE(entry.getPath() == "File/New/Shape Generator...");

    entry.click();
    REQUIRE(windows.getOpen().count("BaseShapeGenerator") == 1);
}

TEST_CASE("BaseShapeMenuEntry/PresetEntryMetadata")
{
    GatedDatabase      db;
    UndoStack          us(db);
    Windows            windows;
    BaseShapeMenuEntry entry("cube", "NewCube", "Cube", "File/New/Cube", db, us, windows);

    REQUIRE(entry.getType() == "NewCube");
    REQUIRE(entry.getLabel() == "Cube");
    REQUIRE(entry.getPath() == "File/New/Cube");
    REQUIRE(!entry.getDescription().empty());
}

TEST_CASE("BaseShapeMenuEntry/PresetClickDoesNotThrow")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);
    windows.setInput(client.getGatedDatabase(), client.getDefer());
    BaseShapeMenuEntry entry("cube", "NewCube", "Cube", "File/New/Cube", client.getGatedDatabase(), client.getUndoStack(), windows);

    REQUIRE_NOTHROW(entry.click());
}
#endif
