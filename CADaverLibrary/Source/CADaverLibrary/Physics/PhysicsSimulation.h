#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <vector>

namespace CADacomb::Physics
{
    class CollisionShape;
    class Joint;
    class Physics;
    class RigidBody;
    class SoftBody;
}

class Asset;
class CollisionShapeResource;
class JointAsset;
class Project;
class RigidBodyAsset;
class SoftBodyResource;

// Manages the active physics engine session for stepping rigid bodies, soft bodies, and articulated joints.
class PhysicsSimulation final
{
  public:
    PhysicsSimulation();
    virtual ~PhysicsSimulation();

    void reset();
    void step(Project& project, double deltaTime, const CADacomb::GUID& sessionMergeGuid);

    std::shared_ptr<const CADacomb::Physics::Joint> getJoint(const CADacomb::GUID& jointAssetId) const;

  private:
    bool                                          isZeroGuid(const CADacomb::GUID& guid) const;
    void                                          rebuildWorld(Project& project);
    void                                          rebuildJoints(Project& project);
    void                                          collectCollisionShapes(const Project&                                                   project,
                                                                         const RigidBodyAsset&                                            rigidBodyAsset,
                                                                         std::vector<std::shared_ptr<CADacomb::Physics::CollisionShape>>& outShapes,
                                                                         std::vector<CADacomb::GUID>&                                     outShapeAssetIds) const;
    void                                          syncJointResources(const Project& project, const JointAsset& jointAsset, CADacomb::Physics::Joint& liveJoint);
    bool                                          hasJointOrResourceChanged(const Project& project, const JointAsset& jointAsset) const;
    void                                          resolveJointEndpoints(const Project& project, const CADacomb::GUID& jointAssetId, CADacomb::GUID& outBodyAId, CADacomb::GUID& outBodyBId) const;
    size_t                                        getAttachmentDepth(const Project& project, const CADacomb::GUID& assetId) const;
    void                                          applySimulatedWorldTransform(Project& project, const CADacomb::GUID& assetId, const glm::dmat4& worldTransform) const;
    std::shared_ptr<const SoftBodyResource>       getLinkedSoftBodyResource(const Project& project, const CADacomb::GUID& assetId) const;
    std::shared_ptr<const CollisionShapeResource> getLinkedCollisionShapeResource(const Project& project, const CADacomb::GUID& assetId) const;

    std::unique_ptr<CADacomb::Physics::Physics>                             physics;
    std::map<CADacomb::GUID, std::shared_ptr<CADacomb::Physics::RigidBody>> bodies;
    std::map<CADacomb::GUID, std::vector<CADacomb::GUID>>                   bodyShapeAssets;
    std::map<CADacomb::GUID, std::shared_ptr<CADacomb::Physics::SoftBody>>  softBodies;
    std::map<CADacomb::GUID, std::shared_ptr<CADacomb::Physics::Joint>>     joints;
    std::map<CADacomb::GUID, size_t>                                        assetRevisions;
    CADacomb::GUID                                                          activeSessionGuid;
};
