#include "Geometry/Generator/GenerateCurveSdfCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Region/BoxRegionAsset.h"

GenerateCurveSdfCommand::GenerateCurveSdfCommand() {}

GenerateCurveSdfCommand::~GenerateCurveSdfCommand() {}

std::string GenerateCurveSdfCommand::getType() const
{
    return "GenerateCurveSdf";
}

int GenerateCurveSdfCommand::getVersion() const
{
    return 1;
}

std::string GenerateCurveSdfCommand::getDescription() const
{
    return "Command: GenerateCurveSdf\n"
           "Version: 1\n"
           "Purpose: Generates a BoxRegionAsset with a linked formula-driven CurveSdfResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"expression\": <string>,\n"
           "  \"helper\": <string>,\n"
           "  \"samplesPerCurve\": <size_t>,\n"
           "  \"smoothBlend\": <double>,\n"
           "  \"padding\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void GenerateCurveSdfCommand::setInput(const Polyglot::Node& input)
{
    assetGuid       = CADacomb::GUID(input["assetGuid"].asString());
    name            = input["name"].asString();
    expression      = input["expression"].asString();
    helper          = input["helper"].asString();
    samplesPerCurve = input["samplesPerCurve"].asSize();
    smoothBlend     = input["smoothBlend"].asDouble();
    padding         = input["padding"].asDouble();
}

void GenerateCurveSdfCommand::execute(Database& database)
{
    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setId(assetGuid);
    boxRegion->setName(name);
    boxRegion->setBounds(bounds);

    auto curveSdf = std::make_shared<CurveSdfResource>();
    curveSdf->setName(name);
    CADacomb::Formula formula = curveSdf->getFormula();
    formula.setExpression(expression);
    formula.setHelper(helper);
    curveSdf->setFormula(formula);
    curveSdf->setSamplesPerCurve(samplesPerCurve);
    curveSdf->setSmoothBlend(smoothBlend);
    curveSdf->setPadding(padding);

    Project& project = database.getProject();
    project.addAsset(boxRegion);
    project.addAsset(curveSdf);
    project.linkResource(boxRegion->getId(), curveSdf->getId(), "Volume");

    createdRegion   = boxRegion;
    createdResource = curveSdf;
}

bool GenerateCurveSdfCommand::isUndoable() const
{
    return createdRegion != nullptr && createdResource != nullptr;
}

void GenerateCurveSdfCommand::undo(Database& database)
{
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
    if (createdRegion)
    {
        database.getProject().removeAsset(createdRegion->getId());
    }
}

void GenerateCurveSdfCommand::redo(Database& database)
{
    if (createdRegion && createdResource)
    {
        Project& project = database.getProject();
        project.addAsset(createdRegion);
        project.addAsset(createdResource);
        project.linkResource(createdRegion->getId(), createdResource->getId(), "Volume");
    }
}

size_t GenerateCurveSdfCommand::getUndoSize() const
{
    return sizeof(GenerateCurveSdfCommand) + (createdRegion ? createdRegion->getSizeInBytes() : 0) + (createdResource ? createdResource->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GenerateCurveSdfCommand/ExecuteAndUndoRedo")
{
    Database                database;
    CADacomb::GUID          guid = CADacomb::GUID::random();
    GenerateCurveSdfCommand cmd;
    cmd.setInput({
      {            "type",                  "GenerateCurveSdf" },
      {         "version",                                   1 },
      {       "assetGuid",                     guid.toString() },
      {            "name",                     "CurveSdfField" },
      {      "expression", "output[0] = curveDistance - 0.15;" },
      {          "helper",                                  "" },
      { "samplesPerCurve",                                   8 },
      {     "smoothBlend",                                 0.0 },
      {         "padding",                                 0.5 }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(guid));
    CHECK(database.getProject().getAsset(guid)->getType() == "BoxRegion");
    auto linkedCurveSdf = database.getProject().getLinkedAsset(guid, "Volume");
    REQUIRE(linkedCurveSdf != nullptr);
    CHECK(linkedCurveSdf->getType() == "CurveSdf");
    CHECK(cmd.isUndoable());

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(guid));
    CHECK_FALSE(database.getProject().hasAsset(linkedCurveSdf->getId()));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(guid));
    CHECK(database.getProject().getLinkedAsset(guid, "Volume") != nullptr);
}
#endif
