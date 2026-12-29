#include "Physics/SoftBody/SoftBodyResource.h"
#include <cassert>
#include <functional>
#include <map>

#include "Physics/SoftBody/SoftBodySourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

SoftBodyResource::SoftBodyResource()
{
    initializePorts();
}

SoftBodyResource::SoftBodyResource(CADacomb::Physics::SoftBodyMode modeInput,
                                   double                          massInput,
                                   double                          pressureInput,
                                   double                          edgeComplianceInput,
                                   double                          bendComplianceInput,
                                   double                          volumeComplianceInput,
                                   int                             internalResolutionInput,
                                   double                          dampingInput,
                                   double                          frictionInput,
                                   double                          restitutionInput,
                                   int                             solverIterationsInput)
  : modeValue(modeInput)
  , massValue(massInput)
  , pressureValue(pressureInput)
  , edgeComplianceValue(edgeComplianceInput)
  , bendComplianceValue(bendComplianceInput)
  , volumeComplianceValue(volumeComplianceInput)
  , internalResolutionValue(internalResolutionInput)
  , dampingValue(dampingInput)
  , frictionValue(frictionInput)
  , restitutionValue(restitutionInput)
  , solverIterationsValue(solverIterationsInput)
{
    initializePorts();
}

SoftBodyResource::~SoftBodyResource() {}

std::string SoftBodyResource::getType() const
{
    return "SoftBodyResource";
}

std::string SoftBodyResource::getDescription() const
{
    return "Asset: SoftBodyResource\nPurpose: Soft body physics properties. Provides soft body properties 1:1 to a linked TriangulationAsset via a SoftBodySourcePort.";
}

void SoftBodyResource::initializePorts()
{
    addPort(std::make_unique<SoftBodySourcePort>());
}

size_t SoftBodyResource::getSizeInBytes() const
{
    return sizeof(SoftBodyResource);
}

bool SoftBodyResource::hasVisualRepresentation() const
{
    return false;
}

CADacomb::Physics::SoftBodyMode SoftBodyResource::getMode() const
{
    return modeValue;
}

void SoftBodyResource::setMode(CADacomb::Physics::SoftBodyMode modeInput)
{
    modeValue = modeInput;
    markModified();
}

double SoftBodyResource::getMass() const
{
    return massValue;
}

void SoftBodyResource::setMass(double massInput)
{
    massValue = massInput;
    markModified();
}

double SoftBodyResource::getPressure() const
{
    return pressureValue;
}

void SoftBodyResource::setPressure(double pressureInput)
{
    pressureValue = pressureInput;
    markModified();
}

double SoftBodyResource::getEdgeCompliance() const
{
    return edgeComplianceValue;
}

void SoftBodyResource::setEdgeCompliance(double edgeComplianceInput)
{
    edgeComplianceValue = edgeComplianceInput;
    markModified();
}

double SoftBodyResource::getBendCompliance() const
{
    return bendComplianceValue;
}

void SoftBodyResource::setBendCompliance(double bendComplianceInput)
{
    bendComplianceValue = bendComplianceInput;
    markModified();
}

double SoftBodyResource::getVolumeCompliance() const
{
    return volumeComplianceValue;
}

void SoftBodyResource::setVolumeCompliance(double volumeComplianceInput)
{
    volumeComplianceValue = volumeComplianceInput;
    markModified();
}

int SoftBodyResource::getInternalResolution() const
{
    return internalResolutionValue;
}

void SoftBodyResource::setInternalResolution(int internalResolutionInput)
{
    internalResolutionValue = internalResolutionInput;
    markModified();
}

double SoftBodyResource::getDamping() const
{
    return dampingValue;
}

void SoftBodyResource::setDamping(double dampingInput)
{
    dampingValue = dampingInput;
    markModified();
}

double SoftBodyResource::getFriction() const
{
    return frictionValue;
}

void SoftBodyResource::setFriction(double frictionInput)
{
    frictionValue = frictionInput;
    markModified();
}

double SoftBodyResource::getRestitution() const
{
    return restitutionValue;
}

void SoftBodyResource::setRestitution(double restitutionInput)
{
    restitutionValue = restitutionInput;
    markModified();
}

int SoftBodyResource::getSolverIterations() const
{
    return solverIterationsValue;
}

void SoftBodyResource::setSolverIterations(int solverIterationsInput)
{
    solverIterationsValue = solverIterationsInput;
    markModified();
}

std::string SoftBodyResource::modeToString(CADacomb::Physics::SoftBodyMode mode)
{
    if (mode == CADacomb::Physics::SoftBodyMode::InternalStruts)
    {
        return "InternalStruts";
    }
    if (mode == CADacomb::Physics::SoftBodyMode::Volumetric)
    {
        return "Volumetric";
    }
    return "Balloon";
}

CADacomb::Physics::SoftBodyMode SoftBodyResource::modeFromString(const std::string& modeName)
{
    if (modeName == "InternalStruts")
    {
        return CADacomb::Physics::SoftBodyMode::InternalStruts;
    }
    if (modeName == "Volumetric")
    {
        return CADacomb::Physics::SoftBodyMode::Volumetric;
    }
    return CADacomb::Physics::SoftBodyMode::Balloon;
}

Polyglot::Node SoftBodyResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getMode"]             = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(modeToString(modeValue)); });
    api["getMass"]             = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(massValue); });
    api["getPressure"]         = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(pressureValue); });
    api["getEdgeCompliance"]   = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(edgeComplianceValue); });
    api["getBendCompliance"]   = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(bendComplianceValue); });
    api["getVolumeCompliance"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(volumeComplianceValue); });
    api["getInternalResolution"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(internalResolutionValue)); });
    api["getDamping"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(dampingValue); });
    api["getFriction"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(frictionValue); });
    api["getRestitution"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(restitutionValue); });
    api["getSolverIterations"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(solverIterationsValue)); });
    return Polyglot::Node(api);
}

nlohmann::json SoftBodyResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {            "Version",                       1 },
        {               "mode", modeToString(modeValue) },
        {               "mass",               massValue },
        {           "pressure",           pressureValue },
        {     "edgeCompliance",     edgeComplianceValue },
        {     "bendCompliance",     bendComplianceValue },
        {   "volumeCompliance",   volumeComplianceValue },
        { "internalResolution", internalResolutionValue },
        {            "damping",            dampingValue },
        {           "friction",           frictionValue },
        {        "restitution",        restitutionValue },
        {   "solverIterations",   solverIterationsValue }
    };
    return json;
}

void SoftBodyResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    modeValue               = modeFromString(assetData.at("mode").get<std::string>());
    massValue               = assetData.at("mass").get<double>();
    pressureValue           = assetData.at("pressure").get<double>();
    edgeComplianceValue     = assetData.at("edgeCompliance").get<double>();
    bendComplianceValue     = assetData.at("bendCompliance").get<double>();
    volumeComplianceValue   = assetData.at("volumeCompliance").get<double>();
    internalResolutionValue = assetData.at("internalResolution").get<int>();
    dampingValue            = assetData.at("damping").get<double>();
    frictionValue           = assetData.at("friction").get<double>();
    restitutionValue        = assetData.at("restitution").get<double>();
    solverIterationsValue   = assetData.at("solverIterations").get<int>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SoftBodyResource/PortsAndJsonRoundTrip")
{
    SoftBodyResource original(CADacomb::Physics::SoftBodyMode::Balloon, 2.5, 1500.0, 0.002, 0.003, 0.004, 7, 0.3, 0.5, 0.2, 16);
    original.setName("BalloonSoftBody");
    CHECK(original.getType() == "SoftBodyResource");

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 1);
    CHECK(ports[0]->getClassName() == "SoftBodySourcePort");
    CHECK(ports[0]->getType() == "SoftBody");
    CHECK(ports[0]->getGender() == CADacomb::SceneGraph::PortGender::Male);
    CHECK(ports[0]->getMaxLinks() == 1);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    SoftBodyResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "BalloonSoftBody");
    CHECK(restored.getMode() == CADacomb::Physics::SoftBodyMode::Balloon);
    CHECK(restored.getMass() == Catch::Approx(2.5));
    CHECK(restored.getPressure() == Catch::Approx(1500.0));
    CHECK(restored.getSolverIterations() == 16);
}
#endif
