#include "Geometry/Sdf/Commands/GetSdfBindingsCommand.h"

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Core/Database/Database.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"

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

bool GetSdfBindingsCommand::isReadOnly() const
{
    return true;
}

void GetSdfBindingsCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetSdfBindingsCommand::serializeSdfInputs(const CADacomb::Sdf& sdf)
{
    std::vector<Polyglot::Node> numbersArray;
    numbersArray.reserve(sdf.getNumbers().size());
    for (const auto& [numName, numVal] : sdf.getNumbers())
    {
        numbersArray.push_back(Polyglot::Node({
          {  "name", numName },
          { "value",  numVal }
        }));
    }

    std::vector<Polyglot::Node> gradientsArray;
    gradientsArray.reserve(sdf.getGradients().size());
    for (const auto& [gradName, gradVal] : sdf.getGradients())
    {
        gradientsArray.push_back(Polyglot::Node({
          {     "name",                         gradName },
          { "gradient", Polyglot::Node(gradVal.toJson()) }
        }));
    }

    std::vector<Polyglot::Node> sdfChildrenArray;
    auto                        appendBin = [&](const std::map<std::string, std::pair<std::shared_ptr<CADacomb::Sdf>, glm::dmat4>>& bin, const std::string& opStr)
    {
        for (const auto& [childName, childEntry] : bin)
        {
            if (!childEntry.first)
            {
                continue;
            }
            const CADacomb::Sdf&        childSdf     = *childEntry.first;
            const CADacomb::Formula&    childFormula = childSdf.getFormula();
            const glm::dmat4&           m            = childEntry.second;
            std::vector<Polyglot::Node> matNodes;
            matNodes.reserve(16);
            for (int col = 0; col < 4; col++)
            {
                for (int row = 0; row < 4; row++)
                {
                    matNodes.push_back(Polyglot::Node(m[col][row]));
                }
            }

            Polyglot::Node formulaNode({
              {        "name",                          childFormula.getName() },
              {      "helper",                        childFormula.getHelper() },
              {  "expression",                    childFormula.getExpression() },
              {  "inputCount",  static_cast<int>(childFormula.getInputCount()) },
              { "outputCount", static_cast<int>(childFormula.getOutputCount()) }
            });

            sdfChildrenArray.push_back(Polyglot::Node({
              {            "name",                    childName },
              {         "formula",                  formulaNode },
              { "relInvTransform",                     matNodes },
              {              "op",                        opStr },
              {      "smoothness",     childSdf.getSmoothness() },
              {         "enabled",         childSdf.isEnabled() },
              {        "bindings", serializeSdfInputs(childSdf) }
            }));
        }
    };
    appendBin(sdf.getAddChildren(), "Add");
    appendBin(sdf.getSubtractChildren(), "Subtract");
    appendBin(sdf.getIntersectChildren(), "Intersect");

    Polyglot::Node result({
      {     "numbers",     numbersArray },
      {   "gradients",   gradientsArray },
      { "sdfChildren", sdfChildrenArray }
    });
    if (sdf.hasCurveData())
    {
        result["curveData"] = Polyglot::Node(sdf.getCurveData().toJson());
    }
    return result;
}

Polyglot::Node GetSdfBindingsCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto sdfAsset      = std::dynamic_pointer_cast<SdfAsset>(found);
    auto curveSdfAsset = std::dynamic_pointer_cast<CurveSdfAsset>(found);
    if (!sdfAsset && !curveSdfAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not an SdfAsset: " + assetGuid.toString());
    }

    CADacomb::Sdf   resolvedSdf    = sdfAsset ? sdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()) : curveSdfAsset->resolveSdf(database.getProject(), database.getCurrentTime());
    CADacomb::AABB3 combinedBounds = resolvedSdf.getAABB();
    Polyglot::Node  serialized     = serializeSdfInputs(resolvedSdf);

    std::vector<Polyglot::Node> boundsMin = { Polyglot::Node(combinedBounds.getMin().x), Polyglot::Node(combinedBounds.getMin().y), Polyglot::Node(combinedBounds.getMin().z) };
    std::vector<Polyglot::Node> boundsMax = { Polyglot::Node(combinedBounds.getMax().x), Polyglot::Node(combinedBounds.getMax().y), Polyglot::Node(combinedBounds.getMax().z) };

    const CADacomb::Formula& resolvedFormula = resolvedSdf.getFormula();
    Polyglot::Node           formulaNode({
      {        "name",                          resolvedFormula.getName() },
      {      "helper",                        resolvedFormula.getHelper() },
      {  "expression",                    resolvedFormula.getExpression() },
      {  "inputCount",  static_cast<int>(resolvedFormula.getInputCount()) },
      { "outputCount", static_cast<int>(resolvedFormula.getOutputCount()) }
    });

    Polyglot::Node response = createResponse({
      {         "assetGuid",      assetGuid.toString() },
      {           "formula",               formulaNode },
      { "combinedBoundsMin",                 boundsMin },
      { "combinedBoundsMax",                 boundsMax },
      {           "numbers",     serialized["numbers"] },
      {         "gradients",   serialized["gradients"] },
      {       "sdfChildren", serialized["sdfChildren"] }
    });
    if (serialized.contains("curveData"))
    {
        response["curveData"] = serialized["curveData"];
    }
    return response;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Resources/Number/TimeNumberAsset.h"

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

    CADacomb::GUID numTargetPortId;
    CADacomb::GUID gradTargetPortId;
    for (const auto& port : sdfAsset->getPorts())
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
        REQUIRE(database.getProject().getSceneGraph().lock()->connect(conn));
    };

    linkNodes(sdfAsset->getId(), numTargetPortId, constNum->getId(), constNum->getPorts()[0]->getId());
    linkNodes(sdfAsset->getId(), numTargetPortId, timeNum->getId(), timeNum->getPorts()[0]->getId());
    linkNodes(sdfAsset->getId(), gradTargetPortId, gradAsset->getId(), gradAsset->getPorts()[0]->getId());

    GetSdfBindingsCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", sdfAsset->getId().toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "GetSdfBindings");
    CHECK(res.at("numbers").size() == 2);
    CHECK(res.at("gradients").size() == 1);

    CADacomb::Sdf                 resolvedSdf = sdfAsset->resolveSdf(database.getProject(), database.getCurrentTime());
    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   err;
    REQUIRE(evaluator.compile(resolvedSdf.toStandaloneFormula(), err));
    std::vector<float> val = evaluator.evaluate({ 0.0f, 0.0f, 0.0f });
    REQUIRE(val.size() == 1);
    // r = 0.5 + 1.5 * 0.1 + 0.2 = 0.85 => sd at origin = -0.85
    CHECK(val[0] == Catch::Approx(-0.85f).margin(0.01f));
}

#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("GetSdfBindingsCommand/ResolvesNestedSdfChildrenAndCombinedBounds")
{
    Database database;

    auto parentSdf = std::make_shared<SdfAsset>();
    parentSdf->setName("CsgRoot");
    CADacomb::Formula parentFormula;
    parentFormula.setName("sdf");
    parentFormula.setInputCount(3);
    parentFormula.setOutputCount(1);
    parentFormula.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                                "output[0] = length(p) - 0.5;");
    parentSdf->setFormula(parentFormula);
    parentSdf->setAABB(CADacomb::AABB3(glm::dvec3(-0.6), glm::dvec3(0.6)));
    database.getProject().addAsset(parentSdf);

    auto sphereA = std::make_shared<SdfAsset>();
    sphereA->setName("SphereA");
    CADacomb::Formula sphereFormula;
    sphereFormula.setName("sdf");
    sphereFormula.setInputCount(3);
    sphereFormula.setOutputCount(1);
    sphereFormula.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                                "output[0] = length(p) - 0.25;");
    sphereA->setFormula(sphereFormula);
    sphereA->setAABB(CADacomb::AABB3(glm::dvec3(-0.3), glm::dvec3(0.3)));
    database.getProject().addAsset(sphereA);

    auto sphereB = std::make_shared<SdfAsset>();
    sphereB->setName("SphereB");
    sphereB->setFormula(sphereFormula);
    sphereB->setAABB(CADacomb::AABB3(glm::dvec3(-0.6), glm::dvec3(0.6)));
    database.getProject().addAsset(sphereB);

    CADacomb::GUID parentSdfAddPort;
    CADacomb::GUID parentSdfSubPort;
    for (const auto& port : parentSdf->getPorts())
    {
        if (port->getClassName() == "SdfAddPort")
        {
            parentSdfAddPort = port->getId();
        }
        else if (port->getClassName() == "SdfSubtractPort")
        {
            parentSdfSubPort = port->getId();
        }
    }
    CADacomb::GUID sphereASourcePort;
    for (const auto& port : sphereA->getPorts())
    {
        if (port->getClassName() == "SdfSourcePort")
        {
            sphereASourcePort = port->getId();
        }
    }
    CADacomb::GUID sphereBSourcePort;
    for (const auto& port : sphereB->getPorts())
    {
        if (port->getClassName() == "SdfSourcePort")
        {
            sphereBSourcePort = port->getId();
        }
    }
    REQUIRE_FALSE(parentSdfAddPort.isEmpty());
    REQUIRE_FALSE(parentSdfSubPort.isEmpty());
    REQUIRE_FALSE(sphereASourcePort.isEmpty());
    REQUIRE_FALSE(sphereBSourcePort.isEmpty());

    auto graph = database.getProject().getSceneGraph().lock();
    REQUIRE(graph != nullptr);
    if (auto existingA = graph->getParentAttachment(sphereA->getId()).lock())
    {
        graph->disconnect(existingA->getId());
    }
    if (auto existingB = graph->getParentAttachment(sphereB->getId()).lock())
    {
        graph->disconnect(existingB->getId());
    }

    CADacomb::SceneGraph::PortConnection connA;
    connA.setId(CADacomb::GUID::random());
    connA.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    connA.setParentNodeId(parentSdf->getId());
    connA.setParentPortId(parentSdfSubPort);
    connA.setChildNodeId(sphereA->getId());
    connA.setChildPortId(sphereASourcePort);
    REQUIRE(graph->connect(connA));

    CADacomb::SceneGraph::PortConnection connB;
    connB.setId(CADacomb::GUID::random());
    connB.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    connB.setParentNodeId(parentSdf->getId());
    connB.setParentPortId(parentSdfAddPort);
    connB.setChildNodeId(sphereB->getId());
    connB.setChildPortId(sphereBSourcePort);
    connB.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 0.0, 0.0)));
    REQUIRE(graph->connect(connB));

    CADacomb::AABB3 combined = parentSdf->resolveCombinedAABB(database.getProject());
    CHECK(combined.getMax().x == Catch::Approx(2.6));

    std::vector<CADacomb::GUID> reachable = graph->getAssets(database.getProject().getRootAssetId(), true);
    CHECK(std::find(reachable.begin(), reachable.end(), parentSdf->getId()) != reachable.end());
    CHECK(std::find(reachable.begin(), reachable.end(), sphereA->getId()) == reachable.end());
    CHECK(std::find(reachable.begin(), reachable.end(), sphereB->getId()) == reachable.end());

    GetSdfBindingsCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", parentSdf->getId().toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "GetSdfBindings");
    CHECK(res.at("sdfChildren").size() == 2);

    CADacomb::Sdf                 resolvedSdf = parentSdf->resolveSdf(database.getProject(), database.getCurrentTime());
    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   err;
    REQUIRE(evaluator.compile(resolvedSdf.toStandaloneFormula(), err));
    // Origin is carved out by subtracted SphereA (radius 0.25 => +0.25)
    CHECK(evaluator.evaluateSingle3D(0.0, 0.0, 0.0) == Catch::Approx(0.25));
    // SphereB added at x=2 (radius 0.25 => -0.25)
    CHECK(evaluator.evaluateSingle3D(2.0, 0.0, 0.0) == Catch::Approx(-0.25));

    // Hiding SphereA removes the cutout
    sphereA->setVisible(false);
    CADacomb::Sdf resolvedHidden = parentSdf->resolveSdf(database.getProject(), database.getCurrentTime());
    REQUIRE(evaluator.compile(resolvedHidden.toStandaloneFormula(), err));
    CHECK(evaluator.evaluateSingle3D(0.0, 0.0, 0.0) == Catch::Approx(-0.5));
    CHECK(evaluator.evaluateSingle3D(2.0, 0.0, 0.0) == Catch::Approx(-0.25));
    CHECK(evaluator.evaluateSingle3D(1.0, 0.0, 0.0) == Catch::Approx(0.5));
}
#endif
