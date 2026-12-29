#include "Core/IO/AssetLoaderFactory.h"

#include "Animation/FbxAssetLoader.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Cad/CadAssetLoader.h"
#include "Geometry/Sdf/SdfAssetLoader.h"
#include "Geometry/Triangulation/TriangulationAssetLoader.h"
#include "Geometry/Voxel/VoxAssetLoader.h"
#include "Geometry/Voxel/VoxelAssetLoader.h"
#include "Resources/Texture/IO/TextureAssetLoader.h"
#include "Resources/VectorGraphics/VectorGraphicsAssetLoader.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

AssetLoaderFactory::AssetLoaderFactory()
{
    registerLoaders();
}

AssetLoaderFactory::~AssetLoaderFactory() {}

std::unique_ptr<AssetLoader> AssetLoaderFactory::create(const std::string& assetType) const
{
    auto it = creators.find(assetType);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }

    return nullptr;
}

std::string AssetLoaderFactory::resolveAssetType(const std::string& assetType, const Polyglot::Node& source, const std::string& name) const
{
    if (!assetType.empty())
    {
        if (creators.find(assetType) != creators.end())
        {
            return assetType;
        }

        std::string lowerType = assetType;
        std::transform(lowerType.begin(), lowerType.end(), lowerType.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        auto extIt = extensionToType.find(lowerType);
        if (extIt != extensionToType.end())
        {
            return extIt->second;
        }
        return assetType;
    }

    if (IOValueGrabber::isFilePath(source))
    {
        std::string ext   = extractExtension(IOValueGrabber::grabFilePath(source));
        auto        extIt = extensionToType.find(ext);
        if (extIt != extensionToType.end())
        {
            return extIt->second;
        }
    }

    std::string nameExt = extractExtension(name);
    auto        nameIt  = extensionToType.find(nameExt);
    if (nameIt != extensionToType.end())
    {
        return nameIt->second;
    }

    return "";
}

void AssetLoaderFactory::registerLoaders()
{
    creators["Cad"]            = []() { return std::make_unique<CadAssetLoader>(); };
    creators["Fbx"]            = []() { return std::make_unique<FbxAssetLoader>(); };
    creators["Sdf"]            = []() { return std::make_unique<SdfAssetLoader>(); };
    creators["Texture"]        = []() { return std::make_unique<TextureAssetLoader>(); };
    creators["Triangulation"]  = []() { return std::make_unique<TriangulationAssetLoader>(); };
    creators["VectorGraphics"] = []() { return std::make_unique<VectorGraphicsAssetLoader>(); };
    creators["Vox"]            = []() { return std::make_unique<VoxAssetLoader>(); };
    creators["Voxel1Bit"]      = []() { return std::make_unique<VoxelAssetLoader>(); };
    creators["Voxel8Bit"]      = []() { return std::make_unique<VoxelAssetLoader>(); };

    extensionToType["step"]           = "Cad";
    extensionToType["stp"]            = "Cad";
    extensionToType["cad"]            = "Cad";
    extensionToType["fbx"]            = "Fbx";
    extensionToType["sdf"]            = "Sdf";
    extensionToType["png"]            = "Texture";
    extensionToType["jpg"]            = "Texture";
    extensionToType["jpeg"]           = "Texture";
    extensionToType["texture"]        = "Texture";
    extensionToType["stl"]            = "Triangulation";
    extensionToType["triangulation"]  = "Triangulation";
    extensionToType["svg"]            = "VectorGraphics";
    extensionToType["vectorgraphics"] = "VectorGraphics";
    extensionToType["cadacombsvo"]    = "Voxel1Bit";
    extensionToType["svo"]            = "Voxel1Bit";
    extensionToType["voxel1bit"]      = "Voxel1Bit";
    extensionToType["voxel8bit"]      = "Voxel8Bit";
    extensionToType["vox"]            = "Vox";
}

std::string AssetLoaderFactory::extractExtension(const std::string& pathStr) const
{
    std::string ext = std::filesystem::path(pathStr).extension().string();
    if (!ext.empty() && ext.front() == '.')
    {
        ext.erase(0, 1);
    }
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetLoaderFactory/CreateAndResolve")
{
    AssetLoaderFactory factory;
    CHECK(factory.create("Cad") != nullptr);
    CHECK(factory.create("Fbx") != nullptr);
    CHECK(factory.create("Sdf") != nullptr);
    CHECK(factory.create("Texture") != nullptr);
    CHECK(factory.create("Triangulation") != nullptr);
    CHECK(factory.create("Voxel1Bit") != nullptr);
    CHECK(factory.create("Voxel8Bit") != nullptr);
    CHECK(factory.create("Vox") != nullptr);
    CHECK(factory.create("Unknown") == nullptr);

    CHECK(factory.resolveAssetType("Cad", Polyglot::Node("dummy"), "model") == "Cad");
    CHECK(factory.resolveAssetType("", Polyglot::Node("part.step"), "Part") == "Cad");
    CHECK(factory.resolveAssetType("", Polyglot::Node("rig.FBX"), "Rig") == "Fbx");
    CHECK(factory.resolveAssetType("", Polyglot::Node("bone.SDF"), "Bone") == "Sdf");
    CHECK(factory.resolveAssetType("", Polyglot::Node("image.PNG"), "Image") == "Texture");
    CHECK(factory.resolveAssetType("", Polyglot::Node("mesh.STL"), "Mesh") == "Triangulation");
    CHECK(factory.resolveAssetType("", Polyglot::Node("vol.cadacombsvo"), "Vol") == "Voxel1Bit");
    CHECK(factory.resolveAssetType("", Polyglot::Node("castle.VOX"), "Castle") == "Vox");
}
#endif
