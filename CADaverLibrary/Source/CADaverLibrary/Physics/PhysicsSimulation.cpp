#include "Physics/PhysicsSimulation.h"

#include "CADacomb/Simulation/Physics/Jolt/PhysicsJ.h"
#include "CADacomb/Simulation/Physics/Joint/JointAxisFeedback.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "CADacomb/Simulation/Physics/Interface/RigidBody.h"
#include "CADacomb/Simulation/Physics/Interface/SoftBody.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Simulation/Physics/Interface/Joint.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Physics/Joint/JointAsset.h"
#include "Physics/Joint/JointBreakResource.h"
#include "Physics/Joint/JointLimitResource.h"
#include "Physics/Joint/JointMotorResource.h"
#include "Physics/RigidBody/RigidBodyResource.h"
#include "Physics/SoftBody/SoftBodyResource.h"
#include "Core/Database/Project.h"

#include <algorithm>
#include <glm/gtc/matrix_inverse.hpp>
#include <vector>

PhysicsSimulation::PhysicsSimulation() {}

PhysicsSimulation::~PhysicsSimulation() {}

void PhysicsSimulation::reset()
{
    joints.clear();
    bodies.clear();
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
            auto asset = project.getAsset(pair.first);
            if (asset && pair.second && asset->getRevision() != assetRevisions[pair.first])
            {
                pair.second->notifyGeometryChanged();
                assetRevisions[pair.first] = asset->getRevision();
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
    joints.clear();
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

        if (auto voxelAsset = std::dynamic_pointer_cast<VoxelAsset1Bit>(asset))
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

    rebuildJoints(project);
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

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph     = project.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  rootNode  = graph->getRootNode().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  jointNode = graph->getNode(jointAssetId).lock();
    if (!jointNode)
    {
        return;
    }

    CADacomb::GUID originPortId;
    CADacomb::GUID childPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : jointNode->getPorts())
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
            if (rootNode && otherId == rootNode->getId())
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
            if (!rootNode || otherId != rootNode->getId())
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

    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> rootNode = graph->getRootNode().lock();
    if (rootNode && parentAttachment->getParentNodeId() == rootNode->getId())
    {
        project.setAssetTransformation(assetId, worldTransform);
        return;
    }

    glm::dmat4 parentWorld = graph->getWorldTransform(parentAttachment->getParentNodeId());
    glm::dmat4 localTf     = glm::inverse(parentWorld) * worldTransform;
    project.setAssetTransformation(assetId, localTf);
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

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("PhysicsSimulation/JointAssetAttachChainWithDecomposedResources")
{
    Project project;

    auto anchorMesh = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    auto anchor     = std::make_shared<TriangulationAsset>();
    anchor->setTriangulation(std::move(anchorMesh));
    project.addAsset(anchor);
    project.setAssetTransformation(anchor->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 4.0, 0.0)));
    auto anchorRb = std::make_shared<RigidBodyResource>(true);
    project.addAsset(anchorRb);
    REQUIRE(project.linkResource(anchor->getId(), anchorRb->getId(), "Physics"));

    auto armMesh = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::box(1.0f, 0.2f, 0.2f));
    auto arm     = std::make_shared<TriangulationAsset>();
    arm->setTriangulation(std::move(armMesh));
    project.addAsset(arm);
    auto armRb = std::make_shared<RigidBodyResource>(false);
    project.addAsset(armRb);
    REQUIRE(project.linkResource(arm->getId(), armRb->getId(), "Physics"));

    auto jointAsset = std::make_shared<JointAsset>(CADacomb::Physics::JointPreset::Hinge);
    project.addAsset(jointAsset);

    auto graph      = project.getSceneGraph().lock();
    auto anchorNode = graph->getNode(anchor->getId()).lock();
    auto jointNode  = graph->getNode(jointAsset->getId()).lock();
    auto armNode    = graph->getNode(arm->getId()).lock();

    // Re-attach JointAsset to anchor's BasePort and Arm to JointAsset's SingleBasePort
    project.getAssetRegistry().disconnect(graph->getParentAttachment(jointAsset->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection anchorToJoint;
    anchorToJoint.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    anchorToJoint.setParentNodeId(anchor->getId());
    anchorToJoint.setParentPortId(anchorNode->getPorts()[1]->getId());
    anchorToJoint.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(1.5, 0.5, 0.5)));
    anchorToJoint.setChildNodeId(jointAsset->getId());
    anchorToJoint.setChildPortId(jointNode->getPorts()[0]->getId());
    REQUIRE(project.getAssetRegistry().connect(anchorToJoint));

    project.getAssetRegistry().disconnect(graph->getParentAttachment(arm->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection jointToArm;
    jointToArm.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    jointToArm.setParentNodeId(jointAsset->getId());
    jointToArm.setParentPortId(jointNode->getPorts()[1]->getId());
    jointToArm.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(0.2, 0.0, 0.0)));
    jointToArm.setChildNodeId(arm->getId());
    jointToArm.setChildPortId(armNode->getPorts()[0]->getId());
    REQUIRE(project.getAssetRegistry().connect(jointToArm));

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

    auto boxMesh = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    auto box     = std::make_shared<TriangulationAsset>();
    box->setTriangulation(std::move(boxMesh));
    project.addAsset(box);
    project.setAssetTransformation(box->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));
    auto boxRb = std::make_shared<RigidBodyResource>(false);
    project.addAsset(boxRb);
    REQUIRE(project.linkResource(box->getId(), boxRb->getId(), "Physics"));

    auto jointAsset = std::make_shared<JointAsset>(CADacomb::Physics::JointPreset::Fixed);
    project.addAsset(jointAsset);
    project.setAssetTransformation(jointAsset->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));

    auto graph     = project.getSceneGraph().lock();
    auto jointNode = graph->getNode(jointAsset->getId()).lock();
    auto boxNode   = graph->getNode(box->getId()).lock();

    CADacomb::SceneGraph::PortConnection linkChild;
    linkChild.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
    linkChild.setParentNodeId(jointAsset->getId());
    linkChild.setParentPortId(jointNode->getPorts()[1]->getId());
    linkChild.setChildNodeId(box->getId());
    linkChild.setChildPortId(boxNode->getPorts()[0]->getId());
    REQUIRE(project.getAssetRegistry().connect(linkChild));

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
#endif
