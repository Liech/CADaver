#pragma once

#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "Workspace/Selection/SubObjectSelection.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>

// Subobject selection storing selected voxels in a sparse voxel octree for scalable selection up to high resolutions.
class VoxelSubObjectSelection final : public SubObjectSelection
{
  public:
    VoxelSubObjectSelection();
    explicit VoxelSubObjectSelection(uint32_t dimension);
    explicit VoxelSubObjectSelection(std::unique_ptr<CADacomb::SVO<bool>> svo);
    virtual ~VoxelSubObjectSelection();

    virtual std::string                         getType() const override;
    virtual std::shared_ptr<SubObjectSelection> clone() const override;
    virtual bool                                isEmpty() const override;
    virtual void                                merge(const SubObjectSelection& other) override;
    virtual void                                subtract(const SubObjectSelection& other) override;

    virtual nlohmann::json toJson() const override;
    virtual void           fromJson(const nlohmann::json& jsonObject) override;

    uint32_t                   getDimension() const;
    const CADacomb::SVO<bool>& getSVO() const;
    void                       setVoxel(const glm::ivec3& pos, bool selected);
    void                       setRegion(const glm::ivec3& offset, uint32_t size, bool selected);
    bool                       contains(const glm::ivec3& pos) const;
    void                       clear();

  private:
    static uint32_t allocateBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks);
    static void     releaseBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks, uint32_t blockStart);
    static void     copySubtree(const CADacomb::PagedVector<CADacomb::SVONode<bool>>& srcNodes,
                                uint32_t                                              srcIndex,
                                CADacomb::PagedVector<CADacomb::SVONode<bool>>&       dstNodes,
                                std::vector<uint32_t>&                                freeBlocks,
                                uint32_t                                              dstIndex);
    static void     combineSubtrees(const CADacomb::PagedVector<CADacomb::SVONode<bool>>& nodesA,
                                    uint32_t                                              indexA,
                                    const CADacomb::PagedVector<CADacomb::SVONode<bool>>& nodesB,
                                    uint32_t                                              indexB,
                                    CADacomb::PagedVector<CADacomb::SVONode<bool>>&       dstNodes,
                                    std::vector<uint32_t>&                                freeBlocks,
                                    uint32_t                                              dstIndex,
                                    bool                                                  isSubtract);

    std::unique_ptr<CADacomb::SVO<bool>> selectionSvo;
};
