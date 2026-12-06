#include "Database/Asset/Resource/TriangulationSkinningResource.h"

#include "Database/Asset/SkeletonAsset.h"
#include "Database/Asset/Geometry/TriangulationAsset.h"
#include "Database/Port/Target/SkeletonTargetPort.h"
#include "Database/Port/Source/SkinningSourcePort.h"

#include <stdexcept>

TriangulationSkinningResource::TriangulationSkinningResource() {}

TriangulationSkinningResource::~TriangulationSkinningResource() {}

std::string TriangulationSkinningResource::getType() const
{
    return "TriangulationSkinningResource";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> TriangulationSkinningResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<SkinningSourcePort>());
    ports.push_back(std::make_unique<SkeletonTargetPort>());
    return ports;
}

bool TriangulationSkinningResource::canConnect(const CADacomb::SceneGraph::PortConnection&, const CADacomb::Scene::Asset& otherAsset) const
{
    if (const auto* triAsset = dynamic_cast<const TriangulationAsset*>(&otherAsset))
    {
        return skinning.getVertexCount() == triAsset->getTriangulation().vertices.size();
    }

    if (const auto* skeletonAsset = dynamic_cast<const SkeletonAsset*>(&otherAsset))
    {
        size_t jointCount = skeletonAsset->getSkeleton().getJointCount();
        for (const CADacomb::Animation::VertexSkinWeights& vw : skinning.getAllVertexWeights())
        {
            const glm::uvec4& idx = vw.getJointIndices();
            const glm::dvec4& w   = vw.getWeights();
            if ((w.x > 0.0 && idx.x >= jointCount) || (w.y > 0.0 && idx.y >= jointCount) || (w.z > 0.0 && idx.z >= jointCount) || (w.w > 0.0 && idx.w >= jointCount))
            {
                return false;
            }
        }
        return true;
    }

    return true;
}

size_t TriangulationSkinningResource::getSizeInBytes() const
{
    return sizeof(TriangulationSkinningResource) + skinning.getVertexCount() * sizeof(CADacomb::Animation::VertexSkinWeights);
}

bool TriangulationSkinningResource::hasVisualRepresentation() const
{
    return false;
}

const CADacomb::Animation::TriangulationSkinning& TriangulationSkinningResource::getSkinning() const
{
    return skinning;
}

CADacomb::Animation::TriangulationSkinning& TriangulationSkinningResource::getSkinning()
{
    return skinning;
}

void TriangulationSkinningResource::setSkinning(const CADacomb::Animation::TriangulationSkinning& newSkinning)
{
    skinning = newSkinning;
    markModified();
}

nlohmann::json TriangulationSkinningResource::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json indicesArray = nlohmann::json::array();
    nlohmann::json weightsArray = nlohmann::json::array();

    for (const CADacomb::Animation::VertexSkinWeights& vw : skinning.getAllVertexWeights())
    {
        const glm::uvec4& idx = vw.getJointIndices();
        const glm::dvec4& w   = vw.getWeights();
        indicesArray.push_back(idx.x);
        indicesArray.push_back(idx.y);
        indicesArray.push_back(idx.z);
        indicesArray.push_back(idx.w);
        weightsArray.push_back(w.x);
        weightsArray.push_back(w.y);
        weightsArray.push_back(w.z);
        weightsArray.push_back(w.w);
    }

    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {      "Version",            1 },
        { "jointIndices", indicesArray },
        {      "weights", weightsArray }
    };
    return json;
}

void TriangulationSkinningResource::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported TriangulationSkinningResource version");
    }

    const nlohmann::json& indicesArray = assetData.at("jointIndices");
    const nlohmann::json& weightsArray = assetData.at("weights");
    size_t                vertexCount  = indicesArray.size() / 4;

    skinning.resize(vertexCount);
    for (size_t i = 0; i < vertexCount; i++)
    {
        size_t     base = i * 4;
        glm::uvec4 idx(indicesArray[base].get<uint32_t>(), indicesArray[base + 1].get<uint32_t>(), indicesArray[base + 2].get<uint32_t>(), indicesArray[base + 3].get<uint32_t>());
        glm::dvec4 w(weightsArray[base].get<double>(), weightsArray[base + 1].get<double>(), weightsArray[base + 2].get<double>(), weightsArray[base + 3].get<double>());
        skinning.setVertexWeights(i, CADacomb::Animation::VertexSkinWeights(idx, w));
    }

    markModified();
}
