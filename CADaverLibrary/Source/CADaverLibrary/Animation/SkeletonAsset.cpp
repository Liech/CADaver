#include "Animation/SkeletonAsset.h"
#include <cassert>

#include "Animation/SkeletonSourcePort.h"
#include "Animation/AnimationTargetPort.h"
#include <cassert>

#include <cassert>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <stdexcept>

SkeletonAsset::SkeletonAsset()
{
    addPort(std::make_unique<SkeletonSourcePort>());
    addPort(std::make_unique<AnimationTargetPort>());
    syncPortMetrics();
}

SkeletonAsset::~SkeletonAsset() {}

std::string SkeletonAsset::getType() const
{
    return "Skeleton";
}

std::string SkeletonAsset::getDescription() const
{
    return "Asset: Skeleton\nPurpose: Skeletal joint hierarchy. Spatial asset representing a hierarchy of bones with Base, Skeleton and Animation ports. Can be animated by an AnimationResource and drive skinned triangulations.";
}

void SkeletonAsset::syncPortMetrics()
{
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : getPorts())
    {
        if (auto skelPort = std::dynamic_pointer_cast<SkeletonSourcePort>(port))
        {
            skelPort->setJointCount(skeleton.getJointCount());
        }
    }
}

size_t SkeletonAsset::getSizeInBytes() const
{
    return sizeof(SkeletonAsset) + skeleton.getJointCount() * sizeof(CADacomb::Animation::Joint);
}

const CADacomb::Animation::Skeleton& SkeletonAsset::getSkeleton() const
{
    return skeleton;
}

CADacomb::Animation::Skeleton& SkeletonAsset::getSkeleton()
{
    return skeleton;
}

void SkeletonAsset::setSkeleton(const CADacomb::Animation::Skeleton& newSkeleton)
{
    skeleton = newSkeleton;
    syncPortMetrics();
    markModified();
}

nlohmann::json SkeletonAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json jointsArray = nlohmann::json::array();
    for (const CADacomb::Animation::Joint& joint : skeleton.getJoints())
    {
        const CADacomb::Animation::Transform& t        = joint.getRestLocalTransform();
        const glm::dvec3&                     pos      = t.getTranslation();
        const glm::dquat&                     rot      = t.getRotation();
        const glm::dvec3&                     scl      = t.getScale();
        const glm::dmat4&                     invBind  = joint.getInverseBindMatrix();
        nlohmann::json                        matArray = nlohmann::json::array();
        for (int col = 0; col < 4; col++)
        {
            for (int row = 0; row < 4; row++)
            {
                matArray.push_back(invBind[col][row]);
            }
        }

        jointsArray.push_back(nlohmann::json{
          {              "name",                joint.getName() },
          {       "parentIndex",         joint.getParentIndex() },
          {       "translation",        { pos.x, pos.y, pos.z } },
          {          "rotation", { rot.w, rot.x, rot.y, rot.z } },
          {             "scale",        { scl.x, scl.y, scl.z } },
          { "inverseBindMatrix",                       matArray }
        });
    }

    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version",           1 },
        {  "joints", jointsArray }
    };
    return json;
}

void SkeletonAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    CADacomb::Animation::Skeleton loadedSkeleton;
    for (const nlohmann::json& jointJson : assetData.at("joints"))
    {
        std::string           name        = jointJson.at("name").get<std::string>();
        int                   parentIndex = jointJson.at("parentIndex").get<int>();
        const nlohmann::json& posJson     = jointJson.at("translation");
        const nlohmann::json& rotJson     = jointJson.at("rotation");
        const nlohmann::json& sclJson     = jointJson.at("scale");
        const nlohmann::json& matJson     = jointJson.at("inverseBindMatrix");

        glm::dvec3 pos(posJson[0].get<double>(), posJson[1].get<double>(), posJson[2].get<double>());
        glm::dquat rot(rotJson[0].get<double>(), rotJson[1].get<double>(), rotJson[2].get<double>(), rotJson[3].get<double>());
        glm::dvec3 scl(sclJson[0].get<double>(), sclJson[1].get<double>(), sclJson[2].get<double>());

        CADacomb::Animation::Joint joint(name, parentIndex, CADacomb::Animation::Transform(pos, rot, scl));

        glm::dmat4 invBind(1.0);
        for (int col = 0; col < 4; col++)
        {
            for (int row = 0; row < 4; row++)
            {
                invBind[col][row] = matJson[static_cast<size_t>(col * 4 + row)].get<double>();
            }
        }
        joint.setInverseBindMatrix(invBind);
        loadedSkeleton.addJoint(joint);
    }

    skeleton = std::move(loadedSkeleton);
    syncPortMetrics();
    markModified();
}
