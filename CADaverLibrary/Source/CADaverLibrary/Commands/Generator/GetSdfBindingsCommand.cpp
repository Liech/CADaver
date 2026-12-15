#include "Commands/Generator/GetSdfBindingsCommand.h"

#include "Database/Asset/Geometry/SdfAsset.h"
#include "Database/Database.h"

GetSdfBindingsCommand::GetSdfBindingsCommand() {}

GetSdfBindingsCommand::~GetSdfBindingsCommand() {}

std::string GetSdfBindingsCommand::getType() const
{
    return "GetSdfBindings";
}

int GetSdfBindingsCommand::getVersion() const
{
    return 1;
}

std::string GetSdfBindingsCommand::getDescription() const
{
    return "Command: GetSdfBindings\n"
           "Version: 1\n"
           "Purpose: Returns all resolved Number and Gradient uniform bindings connected to an SdfAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSdfBindings\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSdfBindings\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"signature\": <string>,\n"
           "  \"numbers\": [ {\"name\": <string>, \"value\": <double>}, ... ],\n"
           "  \"gradients\": [ {\"name\": <string>, \"samples\": [<float>, ...]}, ... ]\n"
           "}";
}

void GetSdfBindingsCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetSdfBindingsCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto sdfAsset = std::dynamic_pointer_cast<SdfAsset>(found);
    if (!sdfAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not an SdfAsset: " + assetGuid.toString());
    }

    CADacomb::FormulaBindings   bindings = sdfAsset->resolveBindings(database.getProject(), database.getCurrentTime());
    std::vector<Polyglot::Node> numbersArray;
    numbersArray.reserve(bindings.getNumberCount());
    for (size_t i = 0; i < bindings.getNumberCount(); i++)
    {
        numbersArray.push_back(Polyglot::Node({
          {  "name",  bindings.getNumberName(i) },
          { "value", bindings.getNumberValue(i) }
        }));
    }

    std::vector<Polyglot::Node> gradientsArray;
    gradientsArray.reserve(bindings.getGradientCount());
    for (size_t i = 0; i < bindings.getGradientCount(); i++)
    {
        const std::vector<float>&   samples = bindings.getGradientSamples(i);
        std::vector<Polyglot::Node> sampleNodes;
        sampleNodes.reserve(samples.size());
        for (size_t s = 0; s < samples.size(); s++)
        {
            sampleNodes.push_back(Polyglot::Node(static_cast<double>(samples[s])));
        }
        gradientsArray.push_back(Polyglot::Node({
          {    "name", bindings.getGradientName(i) },
          { "samples",                 sampleNodes }
        }));
    }

    return createResponse({
      { "assetGuid",       assetGuid.toString() },
      { "signature", bindings.getSignatureKey() },
      {   "numbers",               numbersArray },
      { "gradients",             gradientsArray }
    });
}

#ifdef ISTESTPROJECT
#include "CADacomb/Formula/FormulaLuaEvaluator.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Database/Asset/GradientAsset.h"
#include "Database/Asset/Number/ConstantNumberAsset.h"
#include "Database/Asset/Number/TimeNumberAsset.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetSdfBindingsCommand/ResolvesConstantTimeAndGradientPorts")
{
    Database database;
    database.setCurrentTime(1.5);

    auto sdfAsset = std::make_shared<SdfAsset>();
    sdfAsset->setName("DynamicSphere");
    CADacomb::Formula formula;
    formula.setName("evalSdf");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                          "float r = baseRadius + animTime * 0.1 + profile(0.5);\n"
                          "output[0] = length(p) - r;");
    sdfAsset->setFormula(formula);
    database.getProject().addAsset(sdfAsset);

    auto constNum = std::make_shared<ConstantNumberAsset>();
    constNum->setName("baseRadius");
    constNum->setValue(0.5);
    database.getProject().addAsset(constNum);

    auto timeNum = std::make_shared<TimeNumberAsset>();
    timeNum->setName("animTime");
    database.getProject().addAsset(timeNum);

    auto gradAsset = std::make_shared<GradientAsset>();
    gradAsset->setName("profile");
    CADacomb::Interpolation::Gradient grad;
    grad.addStop(0.0, 0.0);
    grad.addStop(1.0, 0.4);
    gradAsset->setGradient(grad);
    database.getProject().addAsset(gradAsset);

    auto sdfNode   = sdfAsset->getSceneNode().lock();
    auto constNode = constNum->getSceneNode().lock();
    auto timeNode  = timeNum->getSceneNode().lock();
    auto gradNode  = gradAsset->getSceneNode().lock();
    REQUIRE(sdfNode != nullptr);
    REQUIRE(constNode != nullptr);
    REQUIRE(timeNode != nullptr);
    REQUIRE(gradNode != nullptr);

    CADacomb::GUID numTargetPortId;
    CADacomb::GUID gradTargetPortId;
    for (const auto& port : sdfNode->getPorts())
    {
        if (port->getType() == "Number")
        {
            numTargetPortId = port->getId();
        }
        else if (port->getType() == "Gradient")
        {
            gradTargetPortId = port->getId();
        }
    }
    REQUIRE_FALSE(numTargetPortId.isEmpty());
    REQUIRE_FALSE(gradTargetPortId.isEmpty());

    auto linkNodes = [&](const CADacomb::GUID& parentId, const CADacomb::GUID& parentPortId, const CADacomb::GUID& childId, const CADacomb::GUID& childPortId)
    {
        CADacomb::SceneGraph::PortConnection conn;
        conn.setId(CADacomb::GUID::random());
        conn.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
        conn.setParentNodeId(parentId);
        conn.setParentPortId(parentPortId);
        conn.setChildNodeId(childId);
        conn.setChildPortId(childPortId);
        REQUIRE(database.getProject().getAssetRegistry().connect(conn));
    };

    linkNodes(sdfAsset->getId(), numTargetPortId, constNum->getId(), constNode->getPorts()[0]->getId());
    linkNodes(sdfAsset->getId(), numTargetPortId, timeNum->getId(), timeNode->getPorts()[0]->getId());
    linkNodes(sdfAsset->getId(), gradTargetPortId, gradAsset->getId(), gradNode->getPorts()[0]->getId());

    GetSdfBindingsCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", sdfAsset->getId().toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "GetSdfBindings");
    CHECK(res.at("numbers").size() == 2);
    CHECK(res.at("gradients").size() == 1);

    CADacomb::FormulaBindings     bindings = sdfAsset->resolveBindings(database.getProject(), database.getCurrentTime());
    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   err;
    REQUIRE(evaluator.compile(sdfAsset->getFormula(), bindings, err));
    std::vector<float> val = evaluator.evaluate({ 0.0f, 0.0f, 0.0f });
    REQUIRE(val.size() == 1);
    // r = 0.5 + 1.5 * 0.1 + 0.2 = 0.85 => sd at origin = -0.85
    CHECK(val[0] == Catch::Approx(-0.85f).margin(0.01f));
}
#endif
