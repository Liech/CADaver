#include "Geometry/Sdf/Commands/CreateCurveSdfCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Sdf/CurveSdfAsset.h"

CreateCurveSdfCommand::CreateCurveSdfCommand() {}

CreateCurveSdfCommand::~CreateCurveSdfCommand() {}

std::string CreateCurveSdfCommand::getType() const
{
    return "CreateCurveSdf";
}

int CreateCurveSdfCommand::getVersion() const
{
    return 1;
}

std::string CreateCurveSdfCommand::getDescription() const
{
    return "Command: CreateCurveSdf\n"
           "Version: 1\n"
           "Purpose: Creates a new formula-driven CurveSdfAsset evaluated in the local frame of linked curves.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateCurveSdf\",\n"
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
           "  \"type\": \"CreateCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateCurveSdfCommand::isReadOnly() const
{
    return false;
}

void CreateCurveSdfCommand::setInput(const Polyglot::Node& input)
{
    assetGuid       = CADacomb::GUID(input["assetGuid"].asString());
    name            = input["name"].asString();
    expression      = input["expression"].asString();
    helper          = input["helper"].asString();
    samplesPerCurve = input["samplesPerCurve"].asSize();
    smoothBlend     = input["smoothBlend"].asDouble();
    padding         = input["padding"].asDouble();
}

Polyglot::Node CreateCurveSdfCommand::execute(Database& database)
{
    createdAsset = std::make_shared<CurveSdfAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    CADacomb::Formula formula = createdAsset->getFormula();
    formula.setExpression(expression);
    formula.setHelper(helper);
    createdAsset->setFormula(formula);
    createdAsset->setSamplesPerCurve(samplesPerCurve);
    createdAsset->setSmoothBlend(smoothBlend);
    createdAsset->setPadding(padding);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateCurveSdfCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateCurveSdfCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateCurveSdfCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateCurveSdfCommand::getUndoSize() const
{
    return sizeof(CreateCurveSdfCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
