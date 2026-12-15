#pragma once

#include "CADacomb/Formula/FormulaBindings.h"
#include <cstdint>
#include <memory>

class CadAsset;
class SdfAsset;
class TriangulationAsset;
class VoxelAsset1Bit;
class VoxelAsset8Bit;

// Converts between CAD, SDF, Triangulation, and Voxel assets.
class AssetConverter
{
  public:
    AssetConverter();
    virtual ~AssetConverter();

    static std::shared_ptr<TriangulationAsset> cadToStl(const CadAsset& asset, double precision = 0.1);
    static std::shared_ptr<VoxelAsset1Bit>     cadToSvo(const CadAsset& asset, double precision = 0.1, uint32_t dimension = 64);
    static std::shared_ptr<VoxelAsset1Bit>     sdfToSvo(const SdfAsset& asset, uint32_t dimension = 64, const CADacomb::FormulaBindings& bindings = CADacomb::FormulaBindings());
    static std::shared_ptr<TriangulationAsset> sdfToStl(const SdfAsset& asset, uint32_t resolution = 64, const CADacomb::FormulaBindings& bindings = CADacomb::FormulaBindings());
    static std::shared_ptr<VoxelAsset1Bit>     stlToSvo(const TriangulationAsset& asset, uint32_t dimension = 64);
    static std::shared_ptr<TriangulationAsset> svoToStlBlocky(const VoxelAsset1Bit& asset, int targetDepth = -1);
    static std::shared_ptr<TriangulationAsset> svoToStlSurfaceNets(const VoxelAsset1Bit& asset, int targetDepth = -1);
    static std::shared_ptr<TriangulationAsset> svoToStlMarchingCubes(const VoxelAsset1Bit& asset, int targetDepth = -1);
    static std::shared_ptr<VoxelAsset8Bit>     voxel1BitTo8Bit(const VoxelAsset1Bit& asset, uint8_t fillIndex = 1u);
    static std::shared_ptr<VoxelAsset1Bit>     voxel8BitTo1Bit(const VoxelAsset8Bit& asset);
    static std::shared_ptr<TriangulationAsset> simplifyMeshByPercent(const TriangulationAsset& asset, double targetPercent);
    static std::shared_ptr<TriangulationAsset> simplifyMeshByTriangleCount(const TriangulationAsset& asset, size_t targetTriangleCount);
};
