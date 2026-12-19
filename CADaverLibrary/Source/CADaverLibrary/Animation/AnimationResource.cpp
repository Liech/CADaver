#include "Animation/AnimationResource.h"
#include <cassert>

#include "CADacomb/Simulation/Animation/KeyframeAnimation/InterpolationMode.h"
#include "Animation/AnimationSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

AnimationResource::AnimationResource() {}

AnimationResource::~AnimationResource() {}

std::string AnimationResource::getType() const
{
    return "AnimationResource";
}

std::string AnimationResource::getDescription() const
{
    return "Asset: AnimationResource\nPurpose: Reusable keyframe animation clip. Provides a keyframe AnimationClip via an AnimationSourcePort that can be linked to a SkeletonAsset.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> AnimationResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<AnimationSourcePort>());
    return ports;
}

size_t AnimationResource::getSizeInBytes() const
{
    size_t total = sizeof(AnimationResource);
    for (const CADacomb::Animation::JointTrack& track : clip.getTracks())
    {
        total += sizeof(CADacomb::Animation::JointTrack);
        total += track.getTranslationTrack().getKeyframes().size() * sizeof(CADacomb::Animation::Vec3Keyframe);
        total += track.getRotationTrack().getKeyframes().size() * sizeof(CADacomb::Animation::QuatKeyframe);
        total += track.getScaleTrack().getKeyframes().size() * sizeof(CADacomb::Animation::Vec3Keyframe);
    }
    return total;
}

const CADacomb::Animation::AnimationClip& AnimationResource::getClip() const
{
    return clip;
}

CADacomb::Animation::AnimationClip& AnimationResource::getClip()
{
    return clip;
}

void AnimationResource::setClip(const CADacomb::Animation::AnimationClip& newClip)
{
    clip = newClip;
    markModified();
}

bool AnimationResource::isLooping() const
{
    return looping;
}

void AnimationResource::setLooping(bool newLooping)
{
    looping = newLooping;
    markModified();
}

nlohmann::json AnimationResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json tracksArray = nlohmann::json::array();
    for (const CADacomb::Animation::JointTrack& track : clip.getTracks())
    {
        nlohmann::json translationKeys = nlohmann::json::array();
        for (const CADacomb::Animation::Vec3Keyframe& key : track.getTranslationTrack().getKeyframes())
        {
            const glm::dvec3& v = key.getValue();
            translationKeys.push_back(nlohmann::json{ key.getTime(), v.x, v.y, v.z });
        }

        nlohmann::json rotationKeys = nlohmann::json::array();
        for (const CADacomb::Animation::QuatKeyframe& key : track.getRotationTrack().getKeyframes())
        {
            const glm::dquat& q = key.getValue();
            rotationKeys.push_back(nlohmann::json{ key.getTime(), q.w, q.x, q.y, q.z });
        }

        nlohmann::json scaleKeys = nlohmann::json::array();
        for (const CADacomb::Animation::Vec3Keyframe& key : track.getScaleTrack().getKeyframes())
        {
            const glm::dvec3& v = key.getValue();
            scaleKeys.push_back(nlohmann::json{ key.getTime(), v.x, v.y, v.z });
        }

        tracksArray.push_back(nlohmann::json{
          {                "jointName",                                                 track.getJointName() },
          { "translationInterpolation", static_cast<int>(track.getTranslationTrack().getInterpolationMode()) },
          {          "translationKeys",                                                      translationKeys },
          {    "rotationInterpolation",    static_cast<int>(track.getRotationTrack().getInterpolationMode()) },
          {             "rotationKeys",                                                         rotationKeys },
          {       "scaleInterpolation",       static_cast<int>(track.getScaleTrack().getInterpolationMode()) },
          {                "scaleKeys",                                                            scaleKeys }
        });
    }

    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {  "Version",                  1 },
        {  "looping",            looping },
        {     "name",     clip.getName() },
        { "duration", clip.getDuration() },
        {   "tracks",        tracksArray }
    };
    return json;
}

void AnimationResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    looping = assetData.at("looping").get<bool>();

    CADacomb::Animation::AnimationClip loadedClip(assetData.at("name").get<std::string>());
    loadedClip.setDuration(assetData.at("duration").get<double>());

    for (const nlohmann::json& trackJson : assetData.at("tracks"))
    {
        CADacomb::Animation::JointTrack track(trackJson.at("jointName").get<std::string>());
        track.getTranslationTrack().setInterpolationMode(static_cast<CADacomb::Animation::InterpolationMode>(trackJson.at("translationInterpolation").get<int>()));
        track.getRotationTrack().setInterpolationMode(static_cast<CADacomb::Animation::InterpolationMode>(trackJson.at("rotationInterpolation").get<int>()));
        track.getScaleTrack().setInterpolationMode(static_cast<CADacomb::Animation::InterpolationMode>(trackJson.at("scaleInterpolation").get<int>()));

        for (const nlohmann::json& keyJson : trackJson.at("translationKeys"))
        {
            track.getTranslationTrack().addKeyframe(keyJson[0].get<double>(), glm::dvec3(keyJson[1].get<double>(), keyJson[2].get<double>(), keyJson[3].get<double>()));
        }
        for (const nlohmann::json& keyJson : trackJson.at("rotationKeys"))
        {
            track.getRotationTrack().addKeyframe(keyJson[0].get<double>(), glm::dquat(keyJson[1].get<double>(), keyJson[2].get<double>(), keyJson[3].get<double>(), keyJson[4].get<double>()));
        }
        for (const nlohmann::json& keyJson : trackJson.at("scaleKeys"))
        {
            track.getScaleTrack().addKeyframe(keyJson[0].get<double>(), glm::dvec3(keyJson[1].get<double>(), keyJson[2].get<double>(), keyJson[3].get<double>()));
        }

        loadedClip.addTrack(track);
    }

    clip = std::move(loadedClip);
    markModified();
}
