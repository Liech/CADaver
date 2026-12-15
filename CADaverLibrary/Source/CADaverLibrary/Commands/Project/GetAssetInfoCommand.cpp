#include "Commands/Project/GetAssetInfoCommand.h"

#include "Database/Asset.h"
#include "Database/Asset/ColorGradientAsset.h"
#include "Database/Asset/Geometry/CadAsset.h"
#include "Database/Asset/Geometry/SplitCurveAsset.h"
#include "Database/Asset/Geometry/TriangulationAsset.h"
#include "Database/Asset/Geometry/VoxelAsset1Bit.h"
#include "Database/Asset/Geometry/VoxelAsset8Bit.h"
#include "Database/Asset/GradientAsset.h"
#include "Database/Asset/Resource/AnimationResource.h"
#include "Database/Asset/Resource/ColorTableResource.h"
#include "Database/Asset/Resource/FaceValuesResource.h"
#include "Database/Asset/Resource/TextureResource.h"
#include "Database/Asset/Resource/TriangulationSkinningResource.h"
#include "Database/Asset/Resource/UVResource.h"
#include "Database/Asset/SkeletonAsset.h"
#include "Database/Asset/TextureAsset.h"
#include "Database/Asset/VectorGraphicsAsset.h"
#include "Database/Database.h"

#include <unordered_set>

GetAssetInfoCommand::GetAssetInfoCommand() {}

GetAssetInfoCommand::~GetAssetInfoCommand() {}

std::string GetAssetInfoCommand::getType() const
{
    return "GetAssetInfo";
}

int GetAssetInfoCommand::getVersion() const
{
    return 1;
}

std::string GetAssetInfoCommand::getDescription() const
{
    return "Command: GetAssetInfo\n"
           "Version: 1\n"
           "Purpose: Queries detailed metadata for a specific asset by GUID or name.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetInfo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string> (optional),\n"
           "  \"assetName\": <string> (optional)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetInfo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>,\n"
           "  \"assetType\": <string>,\n"
           "  \"sizeInBytes\": <size_t>,\n"
           "  \"revision\": <size_t>\n"
           "}";
}

void GetAssetInfoCommand::setInput(const Polyglot::Node& node)
{
    if (node.contains("assetGuid"))
    {
        assetGuid = node["assetGuid"].asString();
    }
    if (node.contains("assetName"))
    {
        assetName = node["assetName"].asString();
    }
}

Polyglot::Node GetAssetInfoCommand::execute(Database& database)
{
    std::shared_ptr<Asset> foundAsset = nullptr;

    if (!assetGuid.isEmpty())
    {
        foundAsset = database.getProject().getAsset(assetGuid);
    }

    if (!foundAsset && !assetName.empty())
    {
        const auto& assets = database.getProject().getAssets();
        for (const auto& asset : assets)
        {
            if (asset && asset->getName() == assetName)
            {
                foundAsset = asset;
                break;
            }
        }
    }

    if (!foundAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found");
    }

    uint32_t dimension = 0;
    if (auto voxel1 = std::dynamic_pointer_cast<const VoxelAsset1Bit>(foundAsset))
    {
        dimension = voxel1->getDimension();
    }
    else if (auto voxel8 = std::dynamic_pointer_cast<const VoxelAsset8Bit>(foundAsset))
    {
        dimension = voxel8->getDimension();
    }

    Polyglot::Node response = createResponse({
      {   "assetGuid", foundAsset->getId().toString() },
      {   "assetName",          foundAsset->getName() },
      {   "assetType",          foundAsset->getType() },
      { "sizeInBytes",   foundAsset->getSizeInBytes() },
      {    "revision",      foundAsset->getRevision() },
      {   "dimension",                      dimension }
    });

    if (auto triAsset = std::dynamic_pointer_cast<const TriangulationAsset>(foundAsset))
    {
        const CADacomb::Triangulation& tri   = triAsset->getTriangulation();
        const glm::vec3&               color = triAsset->getMeshColor();
        response["triangleCount"]            = tri.indices.size() / 3;
        response["vertexCount"]              = tri.vertices.size();
        response["meshColor"]                = std::vector<Polyglot::Node>{ color.r, color.g, color.b };
    }
    else if (auto cadAsset = std::dynamic_pointer_cast<const CadAsset>(foundAsset))
    {
        const std::vector<size_t>& faceIndices = cadAsset->getTriangleFaceIndices();
        std::unordered_set<size_t> uniqueFaces(faceIndices.begin(), faceIndices.end());
        const glm::vec3&           color = cadAsset->getMeshColor();
        response["faceCount"]            = uniqueFaces.size();
        response["triangleCount"]        = faceIndices.empty() ? (cadAsset->getTriangulation().indices.size() / 3) : faceIndices.size();
        response["meshColor"]            = std::vector<Polyglot::Node>{ color.r, color.g, color.b };
    }
    else if (auto faceValues = std::dynamic_pointer_cast<const FaceValuesResource>(foundAsset))
    {
        response["faceCount"]  = faceValues->getFaceValueIndices().size();
        response["valueCount"] = faceValues->getValues().size();
    }
    else if (auto uvResource = std::dynamic_pointer_cast<const UVResource>(foundAsset))
    {
        size_t cornerCount        = uvResource->getUVs().getCornerCount();
        response["cornerCount"]   = cornerCount;
        response["triangleCount"] = cornerCount / 3;
    }
    else if (auto skeletonAsset = std::dynamic_pointer_cast<const SkeletonAsset>(foundAsset))
    {
        response["boneCount"] = skeletonAsset->getSkeleton().getJointCount();
    }
    else if (auto animResource = std::dynamic_pointer_cast<const AnimationResource>(foundAsset))
    {
        response["trackCount"] = animResource->getClip().getTracks().size();
        response["duration"]   = animResource->getClip().getDuration();
        response["looping"]    = animResource->isLooping();
    }
    else if (auto skinResource = std::dynamic_pointer_cast<const TriangulationSkinningResource>(foundAsset))
    {
        const CADacomb::Animation::TriangulationSkinning& skinning = skinResource->getSkinning();
        size_t                                            maxBone  = 0;
        bool                                              hasBone  = false;
        for (const CADacomb::Animation::VertexSkinWeights& vw : skinning.getAllVertexWeights())
        {
            const glm::uvec4& indices = vw.getJointIndices();
            const glm::dvec4& weights = vw.getWeights();
            for (int k = 0; k < 4; ++k)
            {
                if (weights[k] > 0.0)
                {
                    if (!hasBone || indices[k] > maxBone)
                    {
                        maxBone = indices[k];
                        hasBone = true;
                    }
                }
            }
        }
        response["vertexCount"] = skinning.getVertexCount();
        response["boneCount"]   = hasBone ? (maxBone + 1) : 0;
    }
    else if (auto texResource = std::dynamic_pointer_cast<const TextureResource>(foundAsset))
    {
        response["width"]  = texResource->getTexture().getWidth();
        response["height"] = texResource->getTexture().getHeight();
    }
    else if (auto texAsset = std::dynamic_pointer_cast<const TextureAsset>(foundAsset))
    {
        response["worldWidth"]  = texAsset->getWorldSize().x;
        response["worldHeight"] = texAsset->getWorldSize().y;
        auto linkedTexture      = database.getProject().getLinkedTexture(foundAsset->getId());
        if (linkedTexture)
        {
            response["linkedTextureGuid"]     = linkedTexture->getId().toString();
            response["linkedTextureRevision"] = linkedTexture->getRevision();
        }
        else
        {
            response["linkedTextureGuid"]     = "";
            response["linkedTextureRevision"] = static_cast<size_t>(0);
        }
    }
    else if (auto colorTableResource = std::dynamic_pointer_cast<const ColorTableResource>(foundAsset))
    {
        response["colorCount"] = colorTableResource->getColorTable().getSize();
    }
    else if (auto gradientAsset = std::dynamic_pointer_cast<const GradientAsset>(foundAsset))
    {
        response["stopCount"]     = gradientAsset->getGradient().getStops().size();
        response["interpolation"] = static_cast<int>(gradientAsset->getGradient().getInterpolation());
    }
    else if (auto colorGradientAsset = std::dynamic_pointer_cast<const ColorGradientAsset>(foundAsset))
    {
        response["stopCount"]     = colorGradientAsset->getColorGradient().getStops().size();
        response["interpolation"] = static_cast<int>(colorGradientAsset->getColorGradient().getInterpolation());
        response["colorSpace"]    = static_cast<int>(colorGradientAsset->getColorGradient().getColorSpace());
    }
    else if (auto splitCurveAsset = std::dynamic_pointer_cast<const SplitCurveAsset>(foundAsset))
    {
        response["mode"]           = static_cast<int>(splitCurveAsset->getSplitMode());
        response["modeName"]       = SplitCurveAsset::modeToString(splitCurveAsset->getSplitMode());
        response["count"]          = splitCurveAsset->getCount();
        response["distance"]       = splitCurveAsset->getDistance();
        response["inputSignature"] = splitCurveAsset->computeInputSignature(database.getProject());
    }
    else if (auto vecAsset = std::dynamic_pointer_cast<const VectorGraphicsAsset>(foundAsset))
    {
        const CADacomb::VectorGraphics::VectorGraphics& vg = vecAsset->getVectorGraphics();
        response["elementCount"]                           = vg.getElements().size();
        response["hasViewBox"]                             = vg.hasViewBox();
        response["viewBoxWidth"]                           = vg.getViewBoxSize().x;
        response["viewBoxHeight"]                          = vg.getViewBoxSize().y;
        response["worldWidth"]                             = vecAsset->getWorldSize().x;
        response["worldHeight"]                            = vecAsset->getWorldSize().y;
    }

    return response;
}

#ifdef ISTESTPROJECT
#include "Database/Asset/Geometry/VoxelAsset1Bit.h"
#include "Database/Asset/Geometry/VoxelAsset8Bit.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetAssetInfoCommand/NotFound")
{
    Database            database;
    GetAssetInfoCommand cmd;
    cmd.setInput({
      {      "type", "GetAssetInfo" },
      {   "version",              1 },
      { "assetName",  "NonExistent" }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "Error");
    CHECK(result.at("command") == "GetAssetInfo");
    CHECK(result.at("errorType") == "AssetNotFound");
}

TEST_CASE("GetAssetInfoCommand/FindByGuid")
{
    Database database;
    auto     asset = std::make_shared<VoxelAsset1Bit>();
    asset->setName("VoxelModel");
    asset->setSVO(std::make_unique<CADacomb::SVO<bool>>(16, false));
    database.getProject().addAsset(asset);

    GetAssetInfoCommand cmd;
    cmd.setInput({
      {      "type",            "GetAssetInfo" },
      {   "version",                         1 },
      { "assetGuid", asset->getId().toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "GetAssetInfo");
    CHECK(result.at("assetGuid") == asset->getId().toString());
    CHECK(result.at("assetName") == "VoxelModel");
    CHECK(result.at("assetType") == "Voxel1Bit");
    CHECK(result.at("sizeInBytes") == asset->getSizeInBytes());
    CHECK(result.at("revision") == asset->getRevision());
    CHECK(result.at("dimension") == 16);
}

TEST_CASE("GetAssetInfoCommand/FindByName")
{
    Database database;
    auto     asset = std::make_shared<VoxelAsset1Bit>();
    asset->setName("NamedModel");
    asset->setSVO(std::make_unique<CADacomb::SVO<bool>>(32, false));
    database.getProject().addAsset(asset);

    GetAssetInfoCommand cmd;
    cmd.setInput({
      {      "type", "GetAssetInfo" },
      {   "version",              1 },
      { "assetName",   "NamedModel" }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "GetAssetInfo");
    CHECK(result.at("assetGuid") == asset->getId().toString());
    CHECK(result.at("assetName") == "NamedModel");
    CHECK(result.at("assetType") == "Voxel1Bit");
    CHECK(result.at("dimension") == 32);
}
#endif
