#pragma once

#include "CADacomb/Simulation/Physics/SoftBodyMode.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless physics resource providing 1:1 soft body properties via a PhysicsSourcePort.
class SoftBodyResource : public Asset
{
  public:
    SoftBodyResource();
    SoftBodyResource(CADacomb::Physics::SoftBodyMode mode,
                     double                          mass,
                     double                          pressure,
                     double                          edgeCompliance,
                     double                          bendCompliance,
                     double                          volumeCompliance,
                     int                             internalResolution,
                     double                          damping,
                     double                          friction,
                     double                          restitution,
                     int                             solverIterations);
    virtual ~SoftBodyResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    bool                                                     canConnect(const CADacomb::SceneGraph::PortConnection& connection, const CADacomb::Scene::Asset& otherAsset) const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    CADacomb::Physics::SoftBodyMode getMode() const;
    void                            setMode(CADacomb::Physics::SoftBodyMode mode);
    double                          getMass() const;
    void                            setMass(double mass);
    double                          getPressure() const;
    void                            setPressure(double pressure);
    double                          getEdgeCompliance() const;
    void                            setEdgeCompliance(double edgeCompliance);
    double                          getBendCompliance() const;
    void                            setBendCompliance(double bendCompliance);
    double                          getVolumeCompliance() const;
    void                            setVolumeCompliance(double volumeCompliance);
    int                             getInternalResolution() const;
    void                            setInternalResolution(int internalResolution);
    double                          getDamping() const;
    void                            setDamping(double damping);
    double                          getFriction() const;
    void                            setFriction(double friction);
    double                          getRestitution() const;
    void                            setRestitution(double restitution);
    int                             getSolverIterations() const;
    void                            setSolverIterations(int solverIterations);

    static std::string                     modeToString(CADacomb::Physics::SoftBodyMode mode);
    static CADacomb::Physics::SoftBodyMode modeFromString(const std::string& modeName);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Physics::SoftBodyMode modeValue               = CADacomb::Physics::SoftBodyMode::Volumetric;
    double                          massValue               = 1.0;
    double                          pressureValue           = 2000.0;
    double                          edgeComplianceValue     = 0.0001;
    double                          bendComplianceValue     = 0.001;
    double                          volumeComplianceValue   = 0.0002;
    int                             internalResolutionValue = 5;
    double                          dampingValue            = 0.25;
    double                          frictionValue           = 0.4;
    double                          restitutionValue        = 0.0;
    int                             solverIterationsValue   = 12;
};
