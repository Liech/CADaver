#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace CADacomb
{
    class AABB3;
    class Sdf;
}

class CadAsset;
class TriangulationAsset;
class Voxel1BitResource;
class Voxel8BitResource;

// Converts between CAD, SDF, Triangulation, and Voxel assets.
class AssetConverter final
{
  public:
    AssetConverter();
    virtual ~AssetConverter();

    static std::shared_ptr<TriangulationAsset> cadToStl(const CadAsset& asset, double precision = 0.1);
    static std::shared_ptr<Voxel1BitResource>  cadToSvo(const CadAsset& asset, CADacomb::AABB3& outBounds, double precision = 0.1, uint32_t dimension = 64);
    static std::shared_ptr<Voxel1BitResource>  sdfToSvo(const CADacomb::Sdf& resolvedSdf, const std::string& name, uint32_t dimension = 64);
    static std::shared_ptr<TriangulationAsset> sdfToStl(const CADacomb::Sdf& resolvedSdf, const std::string& name, uint32_t resolution = 64);
    static std::shared_ptr<Voxel1BitResource>  stlToSvo(const TriangulationAsset& asset, CADacomb::AABB3& outBounds, uint32_t dimension = 64);
    static std::shared_ptr<TriangulationAsset> svoToStlBlocky(const Voxel1BitResource& resource, const CADacomb::AABB3& bounds, int targetDepth = -1);
    static std::shared_ptr<TriangulationAsset> svoToStlSurfaceNets(const Voxel1BitResource& resource, const CADacomb::AABB3& bounds, int targetDepth = -1);
    static std::shared_ptr<TriangulationAsset> svoToStlMarchingCubes(const Voxel1BitResource& resource, const CADacomb::AABB3& bounds, int targetDepth = -1);
    static std::shared_ptr<Voxel8BitResource>  voxel1BitTo8Bit(const Voxel1BitResource& resource, uint8_t fillIndex = 1u);
    static std::shared_ptr<Voxel1BitResource>  voxel8BitTo1Bit(const Voxel8BitResource& resource);
    static std::shared_ptr<TriangulationAsset> simplifyMeshByPercent(const TriangulationAsset& asset, double targetPercent);
    static std::shared_ptr<TriangulationAsset> simplifyMeshByTriangleCount(const TriangulationAsset& asset, size_t targetTriangleCount);
};
