#include "Physics/PhysicsSimulation.h"

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/Roadblock.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Simulation/Physics/Interface/CollisionShape.h"
#include "CADacomb/Simulation/Physics/Interface/CollisionShapeFactory.h"
#include "CADacomb/Simulation/Physics/Interface/Joint.h"
#include "CADacomb/Simulation/Physics/Interface/RigidBody.h"
#include "CADacomb/Simulation/Physics/Interface/SoftBody.h"
#include "CADacomb/Simulation/Physics/Joint/JointAxisFeedback.h"
#include "CADacomb/Simulation/Physics/Jolt/PhysicsJ.h"
#include "Core/Database/Project.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"
#include "Physics/Joint/JointAsset.h"
#include "Physics/Joint/JointBreakResource.h"
#include "Physics/Joint/JointLimitResource.h"
#include "Physics/Joint/JointMotorResource.h"
#include "Physics/RigidBody/RigidBodyAsset.h"
#include "Physics/SoftBody/SoftBodyResource.h"
#include "Region/BoxRegionAsset.h"
#include "Region/RegionContentResolver.h"

#include <algorithm>
#include <glm/gtc/matrix_inverse.hpp>
#include <queue>
#include <set>
#include <vector>

PhysicsSimulation::PhysicsSimulation() {}

PhysicsSimulation::~PhysicsSimulation() {}

void PhysicsSimulation::reset()
{
    joints.clear();
    bodies.clear();
    bodyShapeAssets.clear();
    softBodies.clear();
    assetRevisions.clear();
    physics.reset();
    activeSessionGuid = CADacomb::GUID();
}

std::shared_ptr<const CADacomb::Physics::Joint> PhysicsSimulation::getJoint(const CADacomb::GUID& jointAssetId) const
{
    auto it = joints.find(jointAssetId);
    if (it == joints.end())
    {
        return nullptr;
    }
    return it->second;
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
            if (!pair.second)
            {
                continue;
            }
            bool anyGeometryChanged = false;
            auto shapeIt            = bodyShapeAssets.find(pair.first);
            if (shapeIt != bodyShapeAssets.end())
            {
                for (const CADacomb::GUID& shapeAssetId : shapeIt->second)
                {
                    auto shapeAsset = project.getAsset(shapeAssetId);
                    if (shapeAsset && shapeAsset->getRevision() != assetRevisions[shapeAssetId])
                    {
                        anyGeometryChanged           = true;
                        assetRevisions[shapeAssetId] = shapeAsset->getRevision();
                    }
                }
            }
            if (anyGeometryChanged)
            {
                pair.second->notifyGeometryChanged();
            }
        }

        for (const auto& pair : joints)
        {
            auto jointAsset = std::dynamic_pointer_cast<JointAsset>(project.getAsset(pair.first));
            if (jointAsset && pair.second && hasJointOrResourceChanged(project, *jointAsset))
            {
                syncJointResources(project, *jointAsset, *pair.second);
            }
        }
    }

    physics->step(deltaTime);

    std::vector<CADacomb::GUID> orderedBodyIds;
    orderedBodyIds.reserve(bodies.size());
    for (const auto& pair : bodies)
    {
        if (pair.second && !pair.second->isStatic())
        {
            orderedBodyIds.push_back(pair.first);
        }
    }
    std::sort(
      orderedBodyIds.begin(), orderedBodyIds.end(), [this, &project](const CADacomb::GUID& a, const CADacomb::GUID& b) { return getAttachmentDepth(project, a) < getAttachmentDepth(project, b); });

    for (const CADacomb::GUID& bodyId : orderedBodyIds)
    {
        auto asset = project.getAsset(bodyId);
        auto it    = bodies.find(bodyId);
        if (asset && it != bodies.end() && it->second)
        {
            applySimulatedWorldTransform(project, bodyId, it->second->getTransformation());
            assetRevisions[bodyId] = asset->getRevision();
        }
    }

    for (const auto& pair : softBodies)
    {
        auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(project.getAsset(pair.first));
        if (triAsset && pair.second)
        {
            applySimulatedWorldTransform(project, pair.first, pair.second->getTransformation());
            std::vector<glm::dvec3> deformedVertices = pair.second->getDeformedVertices();
            if (deformedVertices.size() == triAsset->getTriangulation().vertices.size())
            {
                triAsset->getTriangulation().vertices = std::move(deformedVertices);
                triAsset->markModified();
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
    joints.clear();
    bodies.clear();
    bodyShapeAssets.clear();
    softBodies.clear();
    assetRevisions.clear();
    physics = std::make_unique<CADacomb::Physics::PhysicsJ>();

    for (const auto& asset : project.getAssets())
    {
        if (auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset))
        {
            std::shared_ptr<const SoftBodyResource> sbRes = getLinkedSoftBodyResource(project, triAsset->getId());
            if (sbRes)
            {
                auto sb                           = physics->createSoftBody(triAsset->getTriangulation(),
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
                softBodies[triAsset->getId()]     = sb;
                assetRevisions[triAsset->getId()] = triAsset->getRevision();
            }
            continue;
        }

        auto rigidBodyAsset = std::dynamic_pointer_cast<RigidBodyAsset>(asset);
        if (!rigidBodyAsset)
        {
            continue;
        }

        std::vector<std::shared_ptr<CADacomb::Physics::CollisionShape>> shapes;
        std::vector<CADacomb::GUID>                                     shapeAssetIds;
        collectCollisionShapes(project, *rigidBodyAsset, shapes, shapeAssetIds);
        if (shapes.empty())
        {
            continue;
        }

        auto body = physics->createRigidBody(shapes, rigidBodyAsset->getWorldTransform(), rigidBodyAsset->isStatic());
        if (!body)
        {
            continue;
        }

        bodies[rigidBodyAsset->getId()]          = body;
        bodyShapeAssets[rigidBodyAsset->getId()] = shapeAssetIds;
        assetRevisions[rigidBodyAsset->getId()]  = rigidBodyAsset->getRevision();
        for (const CADacomb::GUID& shapeAssetId : shapeAssetIds)
        {
            if (auto shapeAsset = project.getAsset(shapeAssetId))
            {
                assetRevisions[shapeAssetId] = shapeAsset->getRevision();
            }
        }
    }

    rebuildJoints(project);
}

void PhysicsSimulation::collectCollisionShapes(const Project&                                                   project,
                                               const RigidBodyAsset&                                            rigidBodyAsset,
                                               std::vector<std::shared_ptr<CADacomb::Physics::CollisionShape>>& outShapes,
                                               std::vector<CADacomb::GUID>&                                     outShapeAssetIds) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return;
    }

    const CADacomb::Physics::CollisionShapeFactory& shapeFactory = physics->getShapeFactory();
    const glm::dmat4                                invBodyWorld = glm::inverse(rigidBodyAsset.getWorldTransform());
    const bool                                      isStatic     = rigidBodyAsset.isStatic();

    std::queue<CADacomb::GUID> pending;
    std::set<CADacomb::GUID>   visited;
    pending.push(rigidBodyAsset.getId());
    visited.insert(rigidBodyAsset.getId());

    while (!pending.empty())
    {
        CADacomb::GUID currentId = pending.front();
        pending.pop();

        std::shared_ptr<const Asset> currentAsset = project.getAsset(currentId);
        if (!currentAsset)
        {
            continue;
        }

        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(currentId))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Attach || conn->getParentNodeId() != currentId)
            {
                continue;
            }

            std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort      = currentAsset->getPort(conn->getParentPortId()).lock();
            const auto*                                       parentRoadblock = dynamic_cast<const CADacomb::SceneGraph::Roadblock*>(parentPort.get());
            if (parentRoadblock != nullptr && parentRoadblock->isRoadblock())
            {
                continue;
            }

            CADacomb::GUID childId = conn->getChildNodeId();
            if (visited.count(childId) > 0)
            {
                continue;
            }
            visited.insert(childId);

            std::shared_ptr<const Asset> childAsset = project.getAsset(childId);
            if (!childAsset)
            {
                continue;
            }

            // Stop at nested RigidBodyAsset boundaries.
            if (std::dynamic_pointer_cast<const RigidBodyAsset>(childAsset))
            {
                continue;
            }

            std::shared_ptr<const CollisionShapeResource> shapeRes = getLinkedCollisionShapeResource(project, childId);
            if (shapeRes)
            {
                glm::dmat4                                         localTransform = invBodyWorld * childAsset->getWorldTransform();
                double                                             friction       = shapeRes->getFriction();
                double                                             restitution    = shapeRes->getRestitution();
                std::shared_ptr<CADacomb::Physics::CollisionShape> builtShape;

                if (auto voxelAsset = std::dynamic_pointer_cast<const VoxelAsset1Bit>(childAsset))
                {
                    builtShape = shapeFactory.createSVO(voxelAsset->getSVO(), voxelAsset->getAABB(), localTransform, friction, restitution);
                }
                else if (auto triAsset = std::dynamic_pointer_cast<const TriangulationAsset>(childAsset))
                {
                    builtShape = shapeFactory.createMesh(triAsset->getTriangulation(), isStatic, localTransform, friction, restitution);
                }
                else if (auto cadAsset = std::dynamic_pointer_cast<const CadAsset>(childAsset))
                {
                    builtShape = shapeFactory.createMesh(cadAsset->getTriangulation(), isStatic, localTransform, friction, restitution);
                }

                if (builtShape)
                {
                    outShapes.push_back(builtShape);
                    outShapeAssetIds.push_back(childId);
                }
            }

            for (const CADacomb::GUID& contentId : RegionContentResolver::getLinkedContentIds(*graph, *childAsset))
            {
                std::shared_ptr<const Asset>                  contentAsset    = project.getAsset(contentId);
                std::shared_ptr<const CollisionShapeResource> contentShapeRes = getLinkedCollisionShapeResource(project, contentId);
                if (!contentAsset || !contentShapeRes)
                {
                    continue;
                }

                glm::dmat4                                         contentLocalTransform = invBodyWorld * childAsset->getWorldTransform();
                double                                             contentFriction       = contentShapeRes->getFriction();
                double                                             contentRestitution    = contentShapeRes->getRestitution();
                std::shared_ptr<CADacomb::Physics::CollisionShape> builtContentShape;

                if (auto voxelAsset = std::dynamic_pointer_cast<const VoxelAsset1Bit>(contentAsset))
                {
                    if (auto boxRegion = std::dynamic_pointer_cast<const BoxRegionAsset>(childAsset))
                    {
                        builtContentShape = shapeFactory.createSVO(voxelAsset->getSVO(), boxRegion->getBounds(), contentLocalTransform, contentFriction, contentRestitution);
                    }
                }
                else if (auto triAsset = std::dynamic_pointer_cast<const TriangulationAsset>(contentAsset))
                {
                    builtContentShape = shapeFactory.createMesh(triAsset->getTriangulation(), isStatic, contentLocalTransform, contentFriction, contentRestitution);
                }
                else if (auto cadAsset = std::dynamic_pointer_cast<const CadAsset>(contentAsset))
                {
                    builtContentShape = shapeFactory.createMesh(cadAsset->getTriangulation(), isStatic, contentLocalTransform, contentFriction, contentRestitution);
                }

                if (builtContentShape)
                {
                    outShapes.push_back(builtContentShape);
                    outShapeAssetIds.push_back(contentId);
                    outShapeAssetIds.push_back(childId);
                }
            }

            pending.push(childId);
        }
    }
}

void PhysicsSimulation::rebuildJoints(Project& project)
{
    for (const auto& asset : project.getAssets())
    {
        auto jointAsset = std::dynamic_pointer_cast<JointAsset>(asset);
        if (!jointAsset)
        {
            continue;
        }

        CADacomb::GUID bodyAId;
        CADacomb::GUID bodyBId;
        resolveJointEndpoints(project, jointAsset->getId(), bodyAId, bodyBId);

        if (softBodies.find(bodyAId) != softBodies.end() || softBodies.find(bodyBId) != softBodies.end())
        {
            continue;
        }

        std::shared_ptr<CADacomb::Physics::RigidBody> bodyA;
        if (!bodyAId.isEmpty())
        {
            auto itA = bodies.find(bodyAId);
            if (itA != bodies.end())
            {
                bodyA = itA->second;
            }
        }

        std::shared_ptr<CADacomb::Physics::RigidBody> bodyB;
        if (!bodyBId.isEmpty())
        {
            auto itB = bodies.find(bodyBId);
            if (itB != bodies.end())
            {
                bodyB = itB->second;
            }
        }

        if (!bodyA && !bodyB)
        {
            continue;
        }

        auto liveJoint = physics->createJoint(bodyA, bodyB, jointAsset->getWorldTransform(), jointAsset->getPreset());
        if (!liveJoint)
        {
            continue;
        }

        joints[jointAsset->getId()] = liveJoint;
        syncJointResources(project, *jointAsset, *liveJoint);
    }
}

void PhysicsSimulation::syncJointResources(const Project& project, const JointAsset& jointAsset, CADacomb::Physics::Joint& liveJoint)
{
    liveJoint.applyPreset(jointAsset.getPreset());
    liveJoint.setSwingType(jointAsset.getSwingType());
    liveJoint.setEnabled(jointAsset.isEnabled());
    liveJoint.setBreakConfig(CADacomb::Physics::JointBreakConfig());
    assetRevisions[jointAsset.getId()] = jointAsset.getRevision();

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(jointAsset.getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link || conn->getParentNodeId() != jointAsset.getId())
        {
            continue;
        }

        std::shared_ptr<const Asset> linked = project.getAsset(conn->getChildNodeId());
        if (!linked)
        {
            continue;
        }

        if (auto limitRes = std::dynamic_pointer_cast<const JointLimitResource>(linked))
        {
            liveJoint.setHardLimit(limitRes->getAxis(), limitRes->getHardLimit());
            liveJoint.setSoftLimit(limitRes->getAxis(), limitRes->getSoftLimit());
            liveJoint.setFriction(limitRes->getAxis(), limitRes->getFriction());
            assetRevisions[limitRes->getId()] = limitRes->getRevision();
        }
        else if (auto motorRes = std::dynamic_pointer_cast<const JointMotorResource>(linked))
        {
            liveJoint.setMotor(motorRes->getAxis(), motorRes->getMotor());
            assetRevisions[motorRes->getId()] = motorRes->getRevision();
        }
        else if (auto breakRes = std::dynamic_pointer_cast<const JointBreakResource>(linked))
        {
            liveJoint.setBreakConfig(breakRes->getBreakConfig());
            assetRevisions[breakRes->getId()] = breakRes->getRevision();
        }
    }
}

bool PhysicsSimulation::hasJointOrResourceChanged(const Project& project, const JointAsset& jointAsset) const
{
    auto it = assetRevisions.find(jointAsset.getId());
    if (it == assetRevisions.end() || it->second != jointAsset.getRevision())
    {
        return true;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(jointAsset.getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link || conn->getParentNodeId() != jointAsset.getId())
        {
            continue;
        }
        std::shared_ptr<const Asset> linked = project.getAsset(conn->getChildNodeId());
        if (!linked)
        {
            continue;
        }
        if (std::dynamic_pointer_cast<const JointLimitResource>(linked) || std::dynamic_pointer_cast<const JointMotorResource>(linked) || std::dynamic_pointer_cast<const JointBreakResource>(linked))
        {
            auto resIt = assetRevisions.find(linked->getId());
            if (resIt == assetRevisions.end() || resIt->second != linked->getRevision())
            {
                return true;
            }
        }
    }

    return false;
}

void PhysicsSimulation::resolveJointEndpoints(const Project& project, const CADacomb::GUID& jointAssetId, CADacomb::GUID& outBodyAId, CADacomb::GUID& outBodyBId) const
{
    outBodyAId = CADacomb::GUID();
    outBodyBId = CADacomb::GUID();

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = project.getSceneGraph().lock();
    CADacomb::GUID                                          rootId     = project.getRootAssetId();
    std::shared_ptr<const CADacomb::Scene::Asset>           jointAsset = graph->getAssets().getAsset(jointAssetId).lock();
    if (!jointAsset)
    {
        return;
    }

    CADacomb::GUID originPortId;
    CADacomb::GUID childPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : jointAsset->getPorts())
    {
        if (port->getClassName() == "OriginPort")
        {
            originPortId = port->getId();
        }
        else if (port->getClassName() == "SingleBasePort")
        {
            childPortId = port->getId();
        }
    }

    if (!originPortId.isEmpty())
    {
        CADacomb::GUID attachedParentId;
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(jointAssetId, originPortId))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn)
            {
                continue;
            }
            CADacomb::GUID otherId = (conn->getParentNodeId() == jointAssetId) ? conn->getChildNodeId() : conn->getParentNodeId();
            if (otherId == rootId)
            {
                continue;
            }
            if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
            {
                outBodyAId = otherId;
                break;
            }
            if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
            {
                attachedParentId = otherId;
            }
        }
        if (outBodyAId.isEmpty() && !attachedParentId.isEmpty())
        {
            outBodyAId = attachedParentId;
        }
    }

    if (!childPortId.isEmpty())
    {
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(jointAssetId, childPortId))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn)
            {
                continue;
            }
            CADacomb::GUID otherId = (conn->getParentNodeId() == jointAssetId) ? conn->getChildNodeId() : conn->getParentNodeId();
            if (otherId != rootId)
            {
                outBodyBId = otherId;
                break;
            }
        }
    }
}

size_t PhysicsSimulation::getAttachmentDepth(const Project& project, const CADacomb::GUID& assetId) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph   = project.getSceneGraph().lock();
    size_t                                                  depth   = 0;
    CADacomb::GUID                                          current = assetId;
    while (auto parentAtt = graph->getParentAttachment(current).lock())
    {
        depth++;
        current = parentAtt->getParentNodeId();
    }
    return depth;
}

void PhysicsSimulation::applySimulatedWorldTransform(Project& project, const CADacomb::GUID& assetId, const glm::dmat4& worldTransform) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph            = project.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttachment = graph->getParentAttachment(assetId).lock();
    if (!parentAttachment)
    {
        return;
    }

    if (parentAttachment->getParentNodeId() == project.getRootAssetId())
    {
        project.setAssetTransformation(assetId, worldTransform);
        return;
    }

    glm::dmat4 parentWorld = graph->getWorldTransform(parentAttachment->getParentNodeId());
    glm::dmat4 localTf     = glm::inverse(parentWorld) * worldTransform;
    project.setAssetTransformation(assetId, localTf);
}

std::shared_ptr<const SoftBodyResource> PhysicsSimulation::getLinkedSoftBodyResource(const Project& project, const CADacomb::GUID& assetId) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(assetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == assetId)
        {
            if (auto linked = std::dynamic_pointer_cast<const SoftBodyResource>(project.getAsset(conn->getChildNodeId())))
            {
                return linked;
            }
        }
    }
    return nullptr;
}

std::shared_ptr<const CollisionShapeResource> PhysicsSimulation::getLinkedCollisionShapeResource(const Project& project, const CADacomb::GUID& assetId) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(assetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == assetId)
        {
            if (auto linked = std::dynamic_pointer_cast<const CollisionShapeResource>(project.getAsset(conn->getChildNodeId())))
            {
                return linked;
            }
        }
    }
    return nullptr;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Region/Ports/VolumeSourcePort.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("PhysicsSimulation/JointAssetAttachChainWithDecomposedResources")
{
    Project project;
    auto    graph    = project.getSceneGraph().lock();
    auto    shapeRes = std::make_shared<CollisionShapeResource>();
    project.addAsset(shapeRes);

    auto anchorBody = std::make_shared<RigidBodyAsset>(true);
    project.addAsset(anchorBody);
    project.setAssetTransformation(anchorBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 4.0, 0.0)));

    auto anchorMesh = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    auto anchor     = std::make_shared<TriangulationAsset>();
    anchor->setTriangulation(std::move(anchorMesh));
    project.addAsset(anchor);
    REQUIRE(project.linkResource(anchor->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(anchor->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection anchorAttach;
    anchorAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    anchorAttach.setParentNodeId(anchorBody->getId());
    anchorAttach.setParentPortId(anchorBody->getPorts()[1]->getId());
    anchorAttach.setChildNodeId(anchor->getId());
    anchorAttach.setChildPortId(anchor->getPorts()[0]->getId());
    REQUIRE(graph->connect(anchorAttach));

    auto armBody = std::make_shared<RigidBodyAsset>(false);
    project.addAsset(armBody);

    auto armMesh = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::box(1.0f, 0.2f, 0.2f));
    auto arm     = std::make_shared<TriangulationAsset>();
    arm->setTriangulation(std::move(armMesh));
    project.addAsset(arm);
    REQUIRE(project.linkResource(arm->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(arm->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection armAttach;
    armAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    armAttach.setParentNodeId(armBody->getId());
    armAttach.setParentPortId(armBody->getPorts()[1]->getId());
    armAttach.setChildNodeId(arm->getId());
    armAttach.setChildPortId(arm->getPorts()[0]->getId());
    REQUIRE(graph->connect(armAttach));

    auto jointAsset = std::make_shared<JointAsset>(CADacomb::Physics::JointPreset::Hinge);
    project.addAsset(jointAsset);

    // Attach JointAsset to anchorBody and armBody to JointAsset
    graph->disconnect(graph->getParentAttachment(jointAsset->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection anchorToJoint;
    anchorToJoint.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    anchorToJoint.setParentNodeId(anchorBody->getId());
    anchorToJoint.setParentPortId(anchorBody->getPorts()[1]->getId());
    anchorToJoint.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(1.5, 0.5, 0.5)));
    anchorToJoint.setChildNodeId(jointAsset->getId());
    anchorToJoint.setChildPortId(jointAsset->getPorts()[0]->getId());
    REQUIRE(graph->connect(anchorToJoint));

    graph->disconnect(graph->getParentAttachment(armBody->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection jointToArm;
    jointToArm.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    jointToArm.setParentNodeId(jointAsset->getId());
    jointToArm.setParentPortId(jointAsset->getPorts()[1]->getId());
    jointToArm.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(0.2, 0.0, 0.0)));
    jointToArm.setChildNodeId(armBody->getId());
    jointToArm.setChildPortId(armBody->getPorts()[0]->getId());
    REQUIRE(graph->connect(jointToArm));

    auto limitRes = std::make_shared<JointLimitResource>(CADacomb::Physics::JointAxis::AngularZ);
    limitRes->setHardLimit(CADacomb::Physics::HardLimit::makeLimited(-0.8, 0.8));
    limitRes->setSoftLimit(CADacomb::Physics::SoftLimit(-0.3, 0.3, 15.0, 2.0));
    project.addAsset(limitRes);
    REQUIRE(project.linkResource(jointAsset->getId(), limitRes->getId(), "JointLimit"));

    auto motorRes = std::make_shared<JointMotorResource>(CADacomb::Physics::JointAxis::AngularZ);
    motorRes->setMotor(CADacomb::Physics::JointMotor::makePosition(0.5, 6000.0, 400.0, 5000.0));
    project.addAsset(motorRes);
    REQUIRE(project.linkResource(jointAsset->getId(), motorRes->getId(), "JointMotor"));

    PhysicsSimulation sim;
    CADacomb::GUID    session = CADacomb::GUID::random();
    sim.step(project, 2.0, session);

    auto liveJoint = sim.getJoint(jointAsset->getId());
    REQUIRE(liveJoint != nullptr);
    auto fb = liveJoint->getAxisFeedback(CADacomb::Physics::JointAxis::AngularZ);
    CHECK(fb.getPosition() == Catch::Approx(0.5).margin(0.1));
    CHECK(fb.getMotorForce() > 100.0);
    CHECK(arm->getWorldTransform()[3].y > 3.5);
}

TEST_CASE("PhysicsSimulation/JointAssetLinkConnectionsAndBreaking")
{
    Project project;
    auto    graph    = project.getSceneGraph().lock();
    auto    shapeRes = std::make_shared<CollisionShapeResource>();
    project.addAsset(shapeRes);

    auto boxBody = std::make_shared<RigidBodyAsset>(false);
    project.addAsset(boxBody);
    project.setAssetTransformation(boxBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));

    auto boxMesh = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    auto box     = std::make_shared<TriangulationAsset>();
    box->setTriangulation(std::move(boxMesh));
    project.addAsset(box);
    REQUIRE(project.linkResource(box->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(box->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection boxAttach;
    boxAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    boxAttach.setParentNodeId(boxBody->getId());
    boxAttach.setParentPortId(boxBody->getPorts()[1]->getId());
    boxAttach.setChildNodeId(box->getId());
    boxAttach.setChildPortId(box->getPorts()[0]->getId());
    REQUIRE(graph->connect(boxAttach));

    auto jointAsset = std::make_shared<JointAsset>(CADacomb::Physics::JointPreset::Fixed);
    project.addAsset(jointAsset);
    project.setAssetTransformation(jointAsset->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));

    CADacomb::SceneGraph::PortConnection linkChild;
    linkChild.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
    linkChild.setParentNodeId(jointAsset->getId());
    linkChild.setParentPortId(jointAsset->getPorts()[1]->getId());
    linkChild.setChildNodeId(boxBody->getId());
    linkChild.setChildPortId(boxBody->getPorts()[0]->getId());
    REQUIRE(graph->connect(linkChild));

    auto breakRes = std::make_shared<JointBreakResource>(CADacomb::Physics::JointBreakConfig(10.0, 0.0));
    project.addAsset(breakRes);
    REQUIRE(project.linkResource(jointAsset->getId(), breakRes->getId(), "JointBreak"));

    PhysicsSimulation sim;
    CADacomb::GUID    session = CADacomb::GUID::random();
    sim.step(project, 0.5, session);

    auto liveJoint = sim.getJoint(jointAsset->getId());
    REQUIRE(liveJoint != nullptr);
    CHECK(liveJoint->isBroken());
    CHECK(liveJoint->getAxisFeedback(CADacomb::Physics::JointAxis::LinearY).isBroken());
    CHECK(box->getWorldTransform()[3].y < 2.8);
}

TEST_CASE("PhysicsSimulation/CompoundRigidBodyCollectsMeshesRegardlessOfVisibility")
{
    Project project;
    auto    graph    = project.getSceneGraph().lock();
    auto    shapeRes = std::make_shared<CollisionShapeResource>();
    shapeRes->setFriction(0.6);
    shapeRes->setRestitution(0.0);
    project.addAsset(shapeRes);

    auto floorBody = std::make_shared<RigidBodyAsset>(true);
    project.addAsset(floorBody);
    project.setAssetTransformation(floorBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, -0.5, 0.0)));

    auto floorMeshData = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    for (glm::dvec3& vertex : floorMeshData->vertices)
    {
        vertex = (vertex - glm::dvec3(0.5)) * glm::dvec3(20.0, 1.0, 20.0);
    }
    auto floorMesh = std::make_shared<TriangulationAsset>();
    floorMesh->setTriangulation(std::move(floorMeshData));
    project.addAsset(floorMesh);
    REQUIRE(project.linkResource(floorMesh->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(floorMesh->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection floorAttach;
    floorAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    floorAttach.setParentNodeId(floorBody->getId());
    floorAttach.setParentPortId(floorBody->getPorts()[1]->getId());
    floorAttach.setChildNodeId(floorMesh->getId());
    floorAttach.setChildPortId(floorMesh->getPorts()[0]->getId());
    REQUIRE(graph->connect(floorAttach));

    auto dynBody = std::make_shared<RigidBodyAsset>(false);
    project.addAsset(dynBody);
    project.setAssetTransformation(dynBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 4.0, 0.0)));

    auto lowerMeshData = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    for (glm::dvec3& vertex : lowerMeshData->vertices)
    {
        vertex -= glm::dvec3(0.5);
    }
    auto lowerMesh = std::make_shared<TriangulationAsset>();
    lowerMesh->setTriangulation(std::move(lowerMeshData));
    lowerMesh->setVisible(false);
    project.addAsset(lowerMesh);
    REQUIRE(project.linkResource(lowerMesh->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(lowerMesh->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection lowerAttach;
    lowerAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    lowerAttach.setParentNodeId(dynBody->getId());
    lowerAttach.setParentPortId(dynBody->getPorts()[1]->getId());
    lowerAttach.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, -1.0, 0.0)));
    lowerAttach.setChildNodeId(lowerMesh->getId());
    lowerAttach.setChildPortId(lowerMesh->getPorts()[0]->getId());
    REQUIRE(graph->connect(lowerAttach));

    auto upperMeshData = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    for (glm::dvec3& vertex : upperMeshData->vertices)
    {
        vertex -= glm::dvec3(0.5);
    }
    auto upperMesh = std::make_shared<TriangulationAsset>();
    upperMesh->setTriangulation(std::move(upperMeshData));
    project.addAsset(upperMesh);
    REQUIRE(project.linkResource(upperMesh->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(upperMesh->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection upperAttach;
    upperAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    upperAttach.setParentNodeId(dynBody->getId());
    upperAttach.setParentPortId(dynBody->getPorts()[1]->getId());
    upperAttach.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 1.0, 0.0)));
    upperAttach.setChildNodeId(upperMesh->getId());
    upperAttach.setChildPortId(upperMesh->getPorts()[0]->getId());
    REQUIRE(graph->connect(upperAttach));

    PhysicsSimulation sim;
    CADacomb::GUID    session = CADacomb::GUID::random();
    sim.step(project, 1.5, session);

    double restingY = dynBody->getWorldTransform()[3].y;
    CHECK(restingY > 1.2);
    CHECK(restingY < 1.9);
}

TEST_CASE("PhysicsSimulation/RigidBodyCollectsLinkedVoxelContentInsideBoxRegion")
{
    Project project;
    auto    graph    = project.getSceneGraph().lock();
    auto    shapeRes = std::make_shared<CollisionShapeResource>();
    shapeRes->setFriction(0.6);
    shapeRes->setRestitution(0.0);
    project.addAsset(shapeRes);

    auto floorBody = std::make_shared<RigidBodyAsset>(true);
    project.addAsset(floorBody);
    project.setAssetTransformation(floorBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, -0.5, 0.0)));

    auto floorMeshData = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    for (glm::dvec3& vertex : floorMeshData->vertices)
    {
        vertex = (vertex - glm::dvec3(0.5)) * glm::dvec3(20.0, 1.0, 20.0);
    }
    auto floorMesh = std::make_shared<TriangulationAsset>();
    floorMesh->setTriangulation(std::move(floorMeshData));
    project.addAsset(floorMesh);
    REQUIRE(project.linkResource(floorMesh->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(floorMesh->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection floorAttach;
    floorAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    floorAttach.setParentNodeId(floorBody->getId());
    floorAttach.setParentPortId(floorBody->getPorts()[1]->getId());
    floorAttach.setChildNodeId(floorMesh->getId());
    floorAttach.setChildPortId(floorMesh->getPorts()[0]->getId());
    REQUIRE(graph->connect(floorAttach));

    auto dynBody = std::make_shared<RigidBodyAsset>(false);
    project.addAsset(dynBody);
    project.setAssetTransformation(dynBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 4.0, 0.0)));

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setBounds(CADacomb::AABB3(glm::dvec3(-0.5, -0.5, -0.5), glm::dvec3(0.5, 0.5, 0.5)));
    boxRegion->setVisible(false);
    project.addAsset(boxRegion);
    graph->disconnect(graph->getParentAttachment(boxRegion->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection boxAttach;
    boxAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    boxAttach.setParentNodeId(dynBody->getId());
    boxAttach.setParentPortId(dynBody->getPorts()[1]->getId());
    boxAttach.setChildNodeId(boxRegion->getId());
    boxAttach.setChildPortId(boxRegion->getPorts()[0]->getId());
    REQUIRE(graph->connect(boxAttach));

    auto voxel = std::make_shared<VoxelAsset1Bit>();
    voxel->addPort(std::make_shared<VolumeSourcePort>());
    auto svo = std::make_unique<CADacomb::SVO<bool>>(4, true);
    voxel->setSVO(std::move(svo));
    project.addAsset(voxel);
    graph->disconnect(graph->getParentAttachment(voxel->getId()).lock()->getId());
    REQUIRE(project.linkResource(boxRegion->getId(), voxel->getId(), "Volume"));
    REQUIRE(project.linkResource(voxel->getId(), shapeRes->getId(), "CollisionShape"));

    PhysicsSimulation sim;
    CADacomb::GUID    session = CADacomb::GUID::random();
    sim.step(project, 1.5, session);

    double restingY = dynBody->getWorldTransform()[3].y;
    CHECK(restingY > 0.3);
    CHECK(restingY < 0.9);
}
#endif
