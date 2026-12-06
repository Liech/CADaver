#include "Database/Physics/PhysicsSimulation.h"

#include "CADacomb/Physics/Jolt/PhysicsJ.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Database/Asset/Geometry/CadAsset.h"
#include "Database/Asset/Resource/RigidBodyResource.h"
#include "Database/Asset/Resource/SoftBodyResource.h"
#include "Database/Asset/Geometry/TriangulationAsset.h"
#include "Database/Asset/Geometry/VoxelAsset.h"
#include "Database/Project.h"

PhysicsSimulation::PhysicsSimulation() {}

PhysicsSimulation::~PhysicsSimulation() {}

void PhysicsSimulation::reset()
{
    bodies.clear();
    softBodies.clear();
    assetRevisions.clear();
    physics.reset();
    activeSessionGuid = CADacomb::GUID();
}

void PhysicsSimulation::step(Project& project, double deltaTime, const CADacomb::GUID& sessionMergeGuid)
{
    if (!physics || isZeroGuid(sessionMergeGuid) || activeSessionGuid != sessionMergeGuid)
    {
        rebuildWorld(project);
        activeSessionGuid = sessionMergeGuid;
    }
    else
    {
        for (const auto& pair : bodies)
        {
            auto asset = project.getAsset(pair.first);
            if (asset && pair.second && asset->getRevision() != assetRevisions[pair.first])
            {
                pair.second->notifyGeometryChanged();
                assetRevisions[pair.first] = asset->getRevision();
            }
        }
    }

    physics->step(deltaTime);

    for (const auto& pair : bodies)
    {
        auto asset = project.getAsset(pair.first);
        if (asset && pair.second && !pair.second->isStatic())
        {
            project.setAssetTransformation(pair.first, pair.second->getTransformation());
            assetRevisions[pair.first] = asset->getRevision();
        }
    }

    for (const auto& pair : softBodies)
    {
        auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(project.getAsset(pair.first));
        if (triAsset && pair.second)
        {
            project.setAssetTransformation(pair.first, pair.second->getTransformation());
            std::vector<glm::dvec3> deformedVertices = pair.second->getDeformedVertices();
            if (deformedVertices.size() == triAsset->getTriangulation().vertices.size())
            {
                triAsset->getTriangulation().vertices = std::move(deformedVertices);
                triAsset->setMeshColor(triAsset->getMeshColor());
            }
            assetRevisions[pair.first] = triAsset->getRevision();
        }
    }
}

bool PhysicsSimulation::isZeroGuid(const CADacomb::GUID& guid) const
{
    return guid.isEmpty();
}

void PhysicsSimulation::rebuildWorld(Project& project)
{
    bodies.clear();
    softBodies.clear();
    assetRevisions.clear();
    physics = std::make_unique<CADacomb::Physics::PhysicsJ>();

    for (const auto& asset : project.getAssets())
    {
        std::shared_ptr<const Asset> physicsRes = getLinkedPhysicsResource(project, asset->getId());
        if (!physicsRes)
        {
            continue;
        }

        if (auto sbRes = std::dynamic_pointer_cast<const SoftBodyResource>(physicsRes))
        {
            if (auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset))
            {
                auto sb                        = physics->createSoftBody(triAsset->getTriangulation(),
                                                                         triAsset->getWorldTransform(),
                                                                         sbRes->getMode(),
                                                                         sbRes->getMass(),
                                                                         sbRes->getPressure(),
                                                                         sbRes->getEdgeCompliance(),
                                                                         sbRes->getBendCompliance(),
                                                                         sbRes->getVolumeCompliance(),
                                                                         sbRes->getInternalResolution(),
                                                                         sbRes->getDamping(),
                                                                         sbRes->getFriction(),
                                                                         sbRes->getRestitution(),
                                                                         sbRes->getSolverIterations());
                softBodies[triAsset->getId()]  = sb;
                assetRevisions[asset->getId()] = asset->getRevision();
            }
            continue;
        }

        auto rbRes = std::dynamic_pointer_cast<const RigidBodyResource>(physicsRes);
        if (!rbRes)
        {
            continue;
        }

        bool isStatic = rbRes->isStatic();

        if (auto voxelAsset = std::dynamic_pointer_cast<VoxelAsset>(asset))
        {
            auto body                      = physics->createRigidBody(voxelAsset->getSVO(), voxelAsset->getAABB(), voxelAsset->getWorldTransform(), isStatic);
            bodies[voxelAsset->getId()]    = body;
            assetRevisions[asset->getId()] = asset->getRevision();
            continue;
        }

        const CADacomb::Triangulation* triangulation = nullptr;
        if (auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset))
        {
            triangulation = &triAsset->getTriangulation();
        }
        else if (auto cadAsset = std::dynamic_pointer_cast<CadAsset>(asset))
        {
            triangulation = &cadAsset->getTriangulation();
        }

        if (!triangulation)
        {
            continue;
        }

        auto body                      = physics->createRigidBody(*triangulation, asset->getWorldTransform(), isStatic);
        bodies[asset->getId()]         = body;
        assetRevisions[asset->getId()] = asset->getRevision();
    }
}

std::shared_ptr<const Asset> PhysicsSimulation::getLinkedPhysicsResource(const Project& project, const CADacomb::GUID& assetId) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(assetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == assetId)
        {
            std::shared_ptr<const Asset> linked = project.getAsset(conn->getChildNodeId());
            if (std::dynamic_pointer_cast<const RigidBodyResource>(linked) || std::dynamic_pointer_cast<const SoftBodyResource>(linked))
            {
                return linked;
            }
        }
    }
    return nullptr;
}
