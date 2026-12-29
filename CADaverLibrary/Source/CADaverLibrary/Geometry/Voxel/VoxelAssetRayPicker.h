#pragma once

#include "CADacomb/Core/Util/PagedVector.h"
#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "CADacomb/Geometry/Volume/SVO/SVONode.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

// Ray and frustum picker for VoxelAsset1Bit and VoxelAsset8Bit.
class VoxelAssetRayPicker final : public AssetRayPicker
{
  public:
    VoxelAssetRayPicker();
    virtual ~VoxelAssetRayPicker();

    virtual CADacomb::AABB3                     getAABB(const Asset& asset) const override;
    virtual PickResult                          pick(const CADacomb::Ray& ray, const Asset& asset) const override;
    virtual bool                                supportsSubObjectFrustumPicking() const override;
    virtual std::shared_ptr<SubObjectSelection> pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const override;
    virtual void rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const override;
    virtual std::shared_ptr<SubObjectSelection> buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                      const Asset&             asset,
                                                                      RectSelectionContainment containment,
                                                                      const std::set<size_t>&  visibleSubObjects) const override;

  private:
    template<typename T>
    static bool     pickClosestVoxelFromSVO(const CADacomb::Ray& ray, const CADacomb::SVO<T>& svo, const CADacomb::AABB3& aabb, double& outDistance, glm::ivec3& outVoxelCoord);
    static bool     pickClosestVoxel(const CADacomb::Ray& ray, const Asset& asset, double& outDistance, glm::ivec3& outVoxelCoord);
    static uint32_t getVoxelDimension(const Asset& asset);
    static uint32_t allocateBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks);
    static void     releaseBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks, uint32_t blockStart);
    template<typename T>
    static void copySubtree(const CADacomb::PagedVector<CADacomb::SVONode<T>>& srcNodes,
                            uint32_t                                           srcIndex,
                            CADacomb::PagedVector<CADacomb::SVONode<bool>>&    dstNodes,
                            std::vector<uint32_t>&                             freeBlocks,
                            uint32_t                                           dstIndex);
    static void buildSolidFrustumNode(const SelectionFrustum&                         localFrustum,
                                      const glm::dvec3&                               aabbMin,
                                      const glm::dvec3&                               voxelScale,
                                      const glm::ivec3&                               offset,
                                      uint32_t                                        nodeDim,
                                      RectSelectionContainment                        containment,
                                      CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes,
                                      std::vector<uint32_t>&                          freeBlocks,
                                      uint32_t                                        dstIndex);
    template<typename T>
    static void       buildFrustumNode(const SelectionFrustum&                            localFrustum,
                                       const glm::dvec3&                                  aabbMin,
                                       const glm::dvec3&                                  voxelScale,
                                       const CADacomb::PagedVector<CADacomb::SVONode<T>>& srcNodes,
                                       uint32_t                                           srcIndex,
                                       const glm::ivec3&                                  offset,
                                       uint32_t                                           nodeDim,
                                       RectSelectionContainment                           containment,
                                       CADacomb::PagedVector<CADacomb::SVONode<bool>>&    dstNodes,
                                       std::vector<uint32_t>&                             freeBlocks,
                                       uint32_t                                           dstIndex);
    static size_t     encodeVoxelCoord(const glm::ivec3& coord);
    static glm::ivec3 decodeVoxelCoord(size_t encoded);
};
