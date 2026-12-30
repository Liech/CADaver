#include "Geometry/Voxel/VoxelAssetRayPicker.h"

#include "CADacomb/Core/Util/Ray.h"
#include "Core/Database/Project.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"
#include "Region/BoxRegionAsset.h"
#include "Workspace/Selection/AnyTrueMergeStrategy.h"
#include "Workspace/Selection/Picking/AssetPicker.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"
#include "Workspace/Selection/Picking/SelectionVisibilityBuffer.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>
#include <limits>
#if defined(_OPENMP)
#include <omp.h>
#endif

VoxelAssetRayPicker::VoxelAssetRayPicker() {}

VoxelAssetRayPicker::~VoxelAssetRayPicker() {}

void VoxelAssetRayPicker::setProject(const Project* newProject)
{
    project = newProject;
}

void VoxelAssetRayPicker::setRegion(const CADacomb::GUID& newRegionId)
{
    regionId = newRegionId;
}

bool VoxelAssetRayPicker::tryGetRegionBounds(CADacomb::AABB3& outBounds) const
{
    if (!project || regionId.isEmpty())
    {
        return false;
    }

    auto box = std::dynamic_pointer_cast<const BoxRegionAsset>(project->getAsset(regionId));
    if (!box)
    {
        return false;
    }

    outBounds = box->getBounds();
    return true;
}

CADacomb::AABB3 VoxelAssetRayPicker::getAABB(const Asset&) const
{
    CADacomb::AABB3 bounds;
    if (tryGetRegionBounds(bounds))
    {
        return bounds;
    }
    return CADacomb::AABB3();
}

uint32_t VoxelAssetRayPicker::getVoxelDimension(const Asset& asset)
{
    if (const auto* voxel1 = dynamic_cast<const Voxel1BitResource*>(&asset))
    {
        return voxel1->getDimension();
    }
    if (const auto* voxel8 = dynamic_cast<const Voxel8BitResource*>(&asset))
    {
        return voxel8->getDimension();
    }
    return 0u;
}

template<typename T>
bool VoxelAssetRayPicker::pickClosestVoxelFromSVO(const CADacomb::Ray& ray, const CADacomb::SVO<T>& svo, const CADacomb::AABB3& aabb, double& outDistance, glm::ivec3& outVoxelCoord)
{
    double entryDist = 0.0;
    if (!AssetPicker::intersectAABB(ray, aabb, entryDist))
    {
        return false;
    }

    const auto& raw = svo.getRaw();
    if (raw.empty())
    {
        return false;
    }

    const int        dimension  = static_cast<int>(svo.getDimension());
    const glm::dvec3 voxelScale = aabb.getSize() / static_cast<double>(dimension);
    const glm::dvec3 aabbMin    = aabb.getMin();

    double     closestDistance = std::numeric_limits<double>::max();
    glm::ivec3 bestNodeOffset(0);
    uint32_t   bestNodeDim = 1;
    bool       hasHit      = false;

    uint32_t   stackNode[128];
    glm::ivec3 stackOffset[128];
    uint32_t   stackDim[128];
    int        stackTop = 0;

    stackNode[stackTop]   = 0;
    stackOffset[stackTop] = glm::ivec3(0);
    stackDim[stackTop]    = static_cast<uint32_t>(dimension);
    stackTop++;

    while (stackTop > 0)
    {
        stackTop--;
        uint32_t   nodeIdx    = stackNode[stackTop];
        glm::ivec3 nodeOffset = stackOffset[stackTop];
        uint32_t   nodeDim    = stackDim[stackTop];

        const CADacomb::SVONode<T>& node = raw[nodeIdx];
        if (node.childPointer == 0xFFFFFFFFu)
        {
            if (node.value == T{})
            {
                continue;
            }

            CADacomb::AABB3 nodeAABB(aabbMin + glm::dvec3(nodeOffset) * voxelScale, aabbMin + glm::dvec3(nodeOffset + glm::ivec3(nodeDim)) * voxelScale);
            double          nodeDist = 0.0;
            if (AssetPicker::intersectAABB(ray, nodeAABB, nodeDist) && nodeDist < closestDistance)
            {
                closestDistance = nodeDist;
                bestNodeOffset  = nodeOffset;
                bestNodeDim     = nodeDim;
                hasHit          = true;
            }
            continue;
        }

        uint32_t   childDim = nodeDim / 2;
        uint32_t   childIndices[8];
        glm::ivec3 childOffsets[8];
        double     childDists[8];
        int        hitCount = 0;

        for (uint32_t octant = 0; octant < 8; octant++)
        {
            uint32_t                    childIdx = node.childPointer + octant;
            const CADacomb::SVONode<T>& child    = raw[childIdx];
            if (child.childPointer == 0xFFFFFFFFu && child.value == T{})
            {
                continue;
            }

            glm::ivec3      childOffset(nodeOffset.x + ((octant & 1u) ? static_cast<int>(childDim) : 0),
                                        nodeOffset.y + ((octant & 2u) ? static_cast<int>(childDim) : 0),
                                        nodeOffset.z + ((octant & 4u) ? static_cast<int>(childDim) : 0));
            CADacomb::AABB3 childAABB(aabbMin + glm::dvec3(childOffset) * voxelScale, aabbMin + glm::dvec3(childOffset + glm::ivec3(childDim)) * voxelScale);

            double childDist = 0.0;
            if (AssetPicker::intersectAABB(ray, childAABB, childDist) && childDist < closestDistance)
            {
                childIndices[hitCount] = childIdx;
                childOffsets[hitCount] = childOffset;
                childDists[hitCount]   = childDist;
                hitCount++;
            }
        }

        // Push farthest first so nearest child is popped first for aggressive pruning.
        for (int i = 0; i < hitCount; i++)
        {
            for (int j = i + 1; j < hitCount; j++)
            {
                if (childDists[j] > childDists[i])
                {
                    std::swap(childDists[i], childDists[j]);
                    std::swap(childIndices[i], childIndices[j]);
                    std::swap(childOffsets[i], childOffsets[j]);
                }
            }
        }

        for (int i = 0; i < hitCount; i++)
        {
            stackNode[stackTop]   = childIndices[i];
            stackOffset[stackTop] = childOffsets[i];
            stackDim[stackTop]    = childDim;
            stackTop++;
        }
    }

    if (!hasHit)
    {
        return false;
    }

    double     minScale   = std::min({ voxelScale.x, voxelScale.y, voxelScale.z });
    glm::dvec3 innerPoint = ray.getOrigin() + ray.getDirection() * (closestDistance + minScale * 1e-3);
    glm::dvec3 gridPos    = (innerPoint - aabb.getMin()) / voxelScale;

    glm::ivec3 minCoord = bestNodeOffset;
    glm::ivec3 maxCoord = bestNodeOffset + glm::ivec3(static_cast<int>(bestNodeDim) - 1);

    outVoxelCoord.x = std::clamp(static_cast<int>(std::floor(gridPos.x)), minCoord.x, maxCoord.x);
    outVoxelCoord.y = std::clamp(static_cast<int>(std::floor(gridPos.y)), minCoord.y, maxCoord.y);
    outVoxelCoord.z = std::clamp(static_cast<int>(std::floor(gridPos.z)), minCoord.z, maxCoord.z);
    outDistance     = closestDistance;
    return true;
}

bool VoxelAssetRayPicker::pickClosestVoxel(const CADacomb::Ray& ray, const Asset& asset, double& outDistance, glm::ivec3& outVoxelCoord) const
{
    CADacomb::AABB3 bounds;
    if (!tryGetRegionBounds(bounds))
    {
        return false;
    }

    if (const auto* voxel8 = dynamic_cast<const Voxel8BitResource*>(&asset))
    {
        if (!voxel8->hasSVO())
        {
            return false;
        }
        return pickClosestVoxelFromSVO(ray, voxel8->getSVO(), bounds, outDistance, outVoxelCoord);
    }
    if (const auto* voxel1 = dynamic_cast<const Voxel1BitResource*>(&asset))
    {
        if (!voxel1->hasSVO())
        {
            return false;
        }
        return pickClosestVoxelFromSVO(ray, voxel1->getSVO(), bounds, outDistance, outVoxelCoord);
    }
    return false;
}

PickResult VoxelAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    PickResult result;

    double     closestDistance = 0.0;
    glm::ivec3 voxelCoord(0);
    if (pickClosestVoxel(ray, asset, closestDistance, voxelCoord))
    {
        result.setHit(asset.getId(), asset.getType(), closestDistance, ray.getOrigin() + ray.getDirection() * closestDistance);
        auto voxelSelection = std::make_shared<VoxelSubObjectSelection>(getVoxelDimension(asset));
        voxelSelection->setVoxel(voxelCoord, true);
        result.setSubObject(voxelSelection);
    }

    return result;
}

bool VoxelAssetRayPicker::supportsSubObjectFrustumPicking() const
{
    return true;
}

uint32_t VoxelAssetRayPicker::allocateBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks)
{
    if (!freeBlocks.empty())
    {
        uint32_t address = freeBlocks.back();
        freeBlocks.pop_back();
        for (uint32_t i = 0; i < 8; i++)
        {
            dstNodes[address + i] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, false };
        }
        return address;
    }

    uint32_t address = static_cast<uint32_t>(dstNodes.size());
    dstNodes.resize(dstNodes.size() + 8);
    return address;
}

void VoxelAssetRayPicker::releaseBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks, uint32_t blockStart)
{
    if (dstNodes.size() == static_cast<size_t>(blockStart) + 8)
    {
        dstNodes.resize(blockStart);
    }
    else
    {
        freeBlocks.push_back(blockStart);
    }
}

template<typename T>
void VoxelAssetRayPicker::copySubtree(const CADacomb::PagedVector<CADacomb::SVONode<T>>& srcNodes,
                                      uint32_t                                           srcIndex,
                                      CADacomb::PagedVector<CADacomb::SVONode<bool>>&    dstNodes,
                                      std::vector<uint32_t>&                             freeBlocks,
                                      uint32_t                                           dstIndex)
{
    const CADacomb::SVONode<T>& srcNode = srcNodes[srcIndex];
    if (srcNode.childPointer == 0xFFFFFFFF)
    {
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, srcNode.value != T{} };
        return;
    }

    uint32_t childStart = allocateBlock(dstNodes, freeBlocks);
    bool     anyTrue    = false;
    bool     allLeaves  = true;
    bool     firstVal   = false;
    bool     allSame    = true;

    for (uint32_t i = 0; i < 8; i++)
    {
        copySubtree(srcNodes, srcNode.childPointer + i, dstNodes, freeBlocks, childStart + i);
        const CADacomb::SVONode<bool>& child = dstNodes[childStart + i];
        if (child.value)
        {
            anyTrue = true;
        }
        if (child.childPointer != 0xFFFFFFFF)
        {
            allLeaves = false;
        }
        if (i == 0)
        {
            firstVal = child.value;
        }
        else if (child.value != firstVal)
        {
            allSame = false;
        }
    }

    if (allLeaves && allSame)
    {
        releaseBlock(dstNodes, freeBlocks, childStart);
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, firstVal };
        return;
    }

    dstNodes[dstIndex] = CADacomb::SVONode<bool>{ childStart, anyTrue };
}

void VoxelAssetRayPicker::buildSolidFrustumNode(const SelectionFrustum&                         localFrustum,
                                                const glm::dvec3&                               aabbMin,
                                                const glm::dvec3&                               voxelScale,
                                                const glm::ivec3&                               offset,
                                                uint32_t                                        nodeDim,
                                                RectSelectionContainment                        containment,
                                                CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes,
                                                std::vector<uint32_t>&                          freeBlocks,
                                                uint32_t                                        dstIndex)
{
    CADacomb::AABB3    nodeAABB(aabbMin + glm::dvec3(offset) * voxelScale, aabbMin + glm::dvec3(offset + glm::ivec3(nodeDim)) * voxelScale);
    FrustumContainment classification = localFrustum.classifyAABB(nodeAABB);

    if (classification == FrustumContainment::Outside)
    {
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, false };
        return;
    }

    if (classification == FrustumContainment::Inside)
    {
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, true };
        return;
    }

    if (nodeDim == 1)
    {
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, containment == RectSelectionContainment::Touch };
        return;
    }

    uint32_t childStart = allocateBlock(dstNodes, freeBlocks);
    uint32_t childDim   = nodeDim / 2;
    bool     anyTrue    = false;
    bool     allLeaves  = true;
    bool     firstVal   = false;
    bool     allSame    = true;

    for (uint32_t octant = 0; octant < 8; octant++)
    {
        glm::ivec3 childOffset(
          offset.x + ((octant & 1u) ? static_cast<int>(childDim) : 0), offset.y + ((octant & 2u) ? static_cast<int>(childDim) : 0), offset.z + ((octant & 4u) ? static_cast<int>(childDim) : 0));
        buildSolidFrustumNode(localFrustum, aabbMin, voxelScale, childOffset, childDim, containment, dstNodes, freeBlocks, childStart + octant);

        const CADacomb::SVONode<bool>& child = dstNodes[childStart + octant];
        if (child.value)
        {
            anyTrue = true;
        }
        if (child.childPointer != 0xFFFFFFFF)
        {
            allLeaves = false;
        }
        if (octant == 0)
        {
            firstVal = child.value;
        }
        else if (child.value != firstVal)
        {
            allSame = false;
        }
    }

    if (allLeaves && allSame)
    {
        releaseBlock(dstNodes, freeBlocks, childStart);
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, firstVal };
        return;
    }

    dstNodes[dstIndex] = CADacomb::SVONode<bool>{ childStart, anyTrue };
}

template<typename T>
void VoxelAssetRayPicker::buildFrustumNode(const SelectionFrustum&                            localFrustum,
                                           const glm::dvec3&                                  aabbMin,
                                           const glm::dvec3&                                  voxelScale,
                                           const CADacomb::PagedVector<CADacomb::SVONode<T>>& srcNodes,
                                           uint32_t                                           srcIndex,
                                           const glm::ivec3&                                  offset,
                                           uint32_t                                           nodeDim,
                                           RectSelectionContainment                           containment,
                                           CADacomb::PagedVector<CADacomb::SVONode<bool>>&    dstNodes,
                                           std::vector<uint32_t>&                             freeBlocks,
                                           uint32_t                                           dstIndex)
{
    CADacomb::AABB3    nodeAABB(aabbMin + glm::dvec3(offset) * voxelScale, aabbMin + glm::dvec3(offset + glm::ivec3(nodeDim)) * voxelScale);
    FrustumContainment classification = localFrustum.classifyAABB(nodeAABB);

    if (classification == FrustumContainment::Outside)
    {
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, false };
        return;
    }

    const CADacomb::SVONode<T>& srcNode = srcNodes[srcIndex];

    if (classification == FrustumContainment::Inside)
    {
        copySubtree(srcNodes, srcIndex, dstNodes, freeBlocks, dstIndex);
        return;
    }

    if (srcNode.childPointer == 0xFFFFFFFF)
    {
        if (srcNode.value == T{})
        {
            dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, false };
            return;
        }

        buildSolidFrustumNode(localFrustum, aabbMin, voxelScale, offset, nodeDim, containment, dstNodes, freeBlocks, dstIndex);
        return;
    }

    uint32_t childStart = allocateBlock(dstNodes, freeBlocks);
    uint32_t childDim   = nodeDim / 2;
    bool     anyTrue    = false;
    bool     allLeaves  = true;
    bool     firstVal   = false;
    bool     allSame    = true;

    for (uint32_t octant = 0; octant < 8; octant++)
    {
        glm::ivec3 childOffset(
          offset.x + ((octant & 1u) ? static_cast<int>(childDim) : 0), offset.y + ((octant & 2u) ? static_cast<int>(childDim) : 0), offset.z + ((octant & 4u) ? static_cast<int>(childDim) : 0));
        buildFrustumNode(localFrustum, aabbMin, voxelScale, srcNodes, srcNode.childPointer + octant, childOffset, childDim, containment, dstNodes, freeBlocks, childStart + octant);

        const CADacomb::SVONode<bool>& child = dstNodes[childStart + octant];
        if (child.value)
        {
            anyTrue = true;
        }
        if (child.childPointer != 0xFFFFFFFF)
        {
            allLeaves = false;
        }
        if (octant == 0)
        {
            firstVal = child.value;
        }
        else if (child.value != firstVal)
        {
            allSame = false;
        }
    }

    if (allLeaves && allSame)
    {
        releaseBlock(dstNodes, freeBlocks, childStart);
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, firstVal };
        return;
    }

    dstNodes[dstIndex] = CADacomb::SVONode<bool>{ childStart, anyTrue };
}

std::shared_ptr<SubObjectSelection> VoxelAssetRayPicker::pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const
{
    CADacomb::AABB3 aabb      = getAABB(asset);
    uint32_t        dimension = getVoxelDimension(asset);

    if (dimension == 0 || localFrustum.classifyAABB(aabb) == FrustumContainment::Outside)
    {
        return std::make_shared<VoxelSubObjectSelection>(dimension);
    }

    const glm::dvec3 voxelScale = aabb.getSize() / static_cast<double>(dimension);

    CADacomb::PagedVector<CADacomb::SVONode<bool>> dstNodes;
    dstNodes.push_back(CADacomb::SVONode<bool>{ 0xFFFFFFFF, false });
    std::vector<uint32_t> freeBlocks;

    if (const auto* voxel8 = dynamic_cast<const Voxel8BitResource*>(&asset))
    {
        const auto& raw = voxel8->getSVO().getRaw();
        if (raw.empty())
        {
            return std::make_shared<VoxelSubObjectSelection>(dimension);
        }
        buildFrustumNode(localFrustum, aabb.getMin(), voxelScale, raw, 0, glm::ivec3(0), dimension, containment, dstNodes, freeBlocks, 0);
    }
    else if (const auto* voxel1 = dynamic_cast<const Voxel1BitResource*>(&asset))
    {
        const auto& raw = voxel1->getSVO().getRaw();
        if (raw.empty())
        {
            return std::make_shared<VoxelSubObjectSelection>(dimension);
        }
        buildFrustumNode(localFrustum, aabb.getMin(), voxelScale, raw, 0, glm::ivec3(0), dimension, containment, dstNodes, freeBlocks, 0);
    }

    auto selectionSvo = std::make_unique<CADacomb::SVO<bool>>(dimension, std::move(dstNodes), std::move(freeBlocks), AnyTrueMergeStrategy::instance());
    return std::make_shared<VoxelSubObjectSelection>(std::move(selectionSvo));
}

size_t VoxelAssetRayPicker::encodeVoxelCoord(const glm::ivec3& coord)
{
    return (static_cast<size_t>(coord.x) & 0x1FFFFF) | ((static_cast<size_t>(coord.y) & 0x1FFFFF) << 21) | ((static_cast<size_t>(coord.z) & 0x1FFFFF) << 42);
}

glm::ivec3 VoxelAssetRayPicker::decodeVoxelCoord(size_t encoded)
{
    return glm::ivec3(static_cast<int>(encoded & 0x1FFFFF), static_cast<int>((encoded >> 21) & 0x1FFFFF), static_cast<int>((encoded >> 42) & 0x1FFFFF));
}

void VoxelAssetRayPicker::rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const
{
    CADacomb::AABB3 aabb = getAABB(asset);

    if (localFrustum.classifyAABB(aabb) == FrustumContainment::Outside)
    {
        return;
    }

    const glm::dmat4& mvp    = localFrustum.getViewProjection();
    glm::dmat4        invMvp = glm::inverse(mvp);

    const glm::dvec2& ndcMin = localFrustum.getNdcMin();
    const glm::dvec2& ndcMax = localFrustum.getNdcMax();
    double            spanX  = ndcMax.x - ndcMin.x;
    double            spanY  = ndcMax.y - ndcMin.y;
    if (spanX <= 1e-9 || spanY <= 1e-9)
    {
        return;
    }

    int    res  = visibilityBuffer.getResolution();
    double resD = static_cast<double>(res);

    // Project AABB corners to tighten pixel scan range inside the selection rect.
    int  minX            = res - 1;
    int  maxX            = 0;
    int  minY            = res - 1;
    int  maxY            = 0;
    bool anyCornerBehind = false;

    const glm::dvec3& bMin = aabb.getMin();
    const glm::dvec3& bMax = aabb.getMax();
    for (int c = 0; c < 8; c++)
    {
        glm::dvec3 corner((c & 1) ? bMax.x : bMin.x, (c & 2) ? bMax.y : bMin.y, (c & 4) ? bMax.z : bMin.z);
        glm::dvec4 clip = mvp * glm::dvec4(corner, 1.0);
        if (clip.w <= 1e-9)
        {
            anyCornerBehind = true;
            break;
        }
        double px = ((clip.x / clip.w - ndcMin.x) / spanX) * resD;
        double py = ((clip.y / clip.w - ndcMin.y) / spanY) * resD;
        minX      = std::min(minX, static_cast<int>(std::floor(px)));
        maxX      = std::max(maxX, static_cast<int>(std::ceil(px)));
        minY      = std::min(minY, static_cast<int>(std::floor(py)));
        maxY      = std::max(maxY, static_cast<int>(std::ceil(py)));
    }

    if (anyCornerBehind)
    {
        minX = 0;
        maxX = res - 1;
        minY = 0;
        maxY = res - 1;
    }
    else
    {
        minX = std::clamp(minX, 0, res - 1);
        maxX = std::clamp(maxX, 0, res - 1);
        minY = std::clamp(minY, 0, res - 1);
        maxY = std::clamp(maxY, 0, res - 1);
    }

#if defined(_OPENMP)
#pragma omp parallel for schedule(dynamic, 4)
#endif
    for (int y = minY; y <= maxY; y++)
    {
        double ndcY = ndcMin.y + ((static_cast<double>(y) + 0.5) / resD) * spanY;
        for (int x = minX; x <= maxX; x++)
        {
            double     ndcX  = ndcMin.x + ((static_cast<double>(x) + 0.5) / resD) * spanX;
            glm::dvec4 nearH = invMvp * glm::dvec4(ndcX, ndcY, -1.0, 1.0);
            glm::dvec4 farH  = invMvp * glm::dvec4(ndcX, ndcY, 1.0, 1.0);
            if (glm::abs(nearH.w) < 1e-12 || glm::abs(farH.w) < 1e-12)
            {
                continue;
            }

            glm::dvec3    nearPt = glm::dvec3(nearH) / nearH.w;
            glm::dvec3    farPt  = glm::dvec3(farH) / farH.w;
            CADacomb::Ray localRay(nearPt, farPt - nearPt);

            double     hitDist = 0.0;
            glm::ivec3 voxelCoord(0);
            if (pickClosestVoxel(localRay, asset, hitDist, voxelCoord))
            {
                glm::dvec3 hitPt = localRay.getOrigin() + localRay.getDirection() * hitDist;
                glm::dvec4 clip  = mvp * glm::dvec4(hitPt, 1.0);
                if (clip.w > 1e-9)
                {
                    visibilityBuffer.setPixel(x, y, clip.z / clip.w, assetIndex, encodeVoxelCoord(voxelCoord));
                }
            }
        }
    }
}

std::shared_ptr<SubObjectSelection> VoxelAssetRayPicker::buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                               const Asset&             asset,
                                                                               RectSelectionContainment containment,
                                                                               const std::set<size_t>&  visibleSubObjects) const
{
    uint32_t        dimension  = getVoxelDimension(asset);
    CADacomb::AABB3 aabb       = getAABB(asset);
    glm::dvec3      voxelScale = aabb.getSize() / static_cast<double>(dimension);

    auto selection = std::make_shared<VoxelSubObjectSelection>(dimension);

    for (size_t encoded : visibleSubObjects)
    {
        glm::ivec3 coord = decodeVoxelCoord(encoded);
        if (containment == RectSelectionContainment::Touch)
        {
            selection->setVoxel(coord, true);
            continue;
        }

        CADacomb::AABB3 voxelAABB(aabb.getMin() + glm::dvec3(coord) * voxelScale, aabb.getMin() + glm::dvec3(coord + glm::ivec3(1)) * voxelScale);
        if (localFrustum.classifyAABB(voxelAABB) == FrustumContainment::Inside)
        {
            selection->setVoxel(coord, true);
        }
    }

    return selection;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("VoxelAssetRayPicker/HitsSolidVoxelNotEmptyAABB")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(box);

    auto asset = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(6, 4, 4), true);
    asset->setSVO(std::move(svo));
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    VoxelAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());

    PickResult hit = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 4.5, 4.5), glm::dvec3(1.0, 0.0, 0.0)), *asset);
    REQUIRE(hit.isHit());
    CHECK(hit.getDistance() == Catch::Approx(8.0).margin(1e-6));
    CHECK(hit.getHitPoint().x == Catch::Approx(6.0).margin(1e-6));
    REQUIRE(hit.hasSubObject());
    auto voxelSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(hit.getSubObject());
    REQUIRE(voxelSub != nullptr);
    CHECK(voxelSub->contains(glm::ivec3(6, 4, 4)));
    CHECK_FALSE(voxelSub->contains(glm::ivec3(5, 4, 4)));

    PickResult miss = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 1.5, 1.5), glm::dvec3(1.0, 0.0, 0.0)), *asset);
    CHECK_FALSE(miss.isHit());

    PickResult fromAbove = picker.pick(CADacomb::Ray(glm::dvec3(6.5, 20.0, 4.5), glm::dvec3(0.0, -1.0, 0.0)), *asset);
    REQUIRE(fromAbove.isHit());
    CHECK(fromAbove.getHitPoint().y == Catch::Approx(5.0).margin(1e-6));
}

TEST_CASE("VoxelAssetRayPicker/PicksClosestOfMultipleVoxels")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(box);

    auto asset = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(2, 4, 4), true);
    svo->setVoxel(glm::ivec3(6, 4, 4), true);
    asset->setSVO(std::move(svo));
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    VoxelAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());

    PickResult hitFromLeft = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 4.5, 4.5), glm::dvec3(1.0, 0.0, 0.0)), *asset);
    REQUIRE(hitFromLeft.isHit());
    CHECK(hitFromLeft.getDistance() == Catch::Approx(4.0).margin(1e-6));
    CHECK(hitFromLeft.getHitPoint().x == Catch::Approx(2.0).margin(1e-6));
    auto leftSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(hitFromLeft.getSubObject());
    REQUIRE(leftSub != nullptr);
    CHECK(leftSub->contains(glm::ivec3(2, 4, 4)));

    PickResult hitFromRight = picker.pick(CADacomb::Ray(glm::dvec3(10.0, 4.5, 4.5), glm::dvec3(-1.0, 0.0, 0.0)), *asset);
    REQUIRE(hitFromRight.isHit());
    CHECK(hitFromRight.getDistance() == Catch::Approx(3.0).margin(1e-6));
    CHECK(hitFromRight.getHitPoint().x == Catch::Approx(7.0).margin(1e-6));
    auto rightSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(hitFromRight.getSubObject());
    REQUIRE(rightSub != nullptr);
    CHECK(rightSub->contains(glm::ivec3(6, 4, 4)));
}

TEST_CASE("VoxelAssetRayPicker/EmptySVO")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(box);

    auto asset = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(8, false);
    asset->setSVO(std::move(svo));
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    VoxelAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());
    PickResult hit = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 4.5, 4.5), glm::dvec3(1.0, 0.0, 0.0)), *asset);
    CHECK_FALSE(hit.isHit());
}

TEST_CASE("VoxelAssetRayPicker/FrustumSelectsHalfOf2048SolidSVOFast")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(1.0, 1.0, 1.0)));
    project.addAsset(box);

    auto asset = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(2048, true);
    asset->setSVO(std::move(svo));
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    glm::dmat4 view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4 proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, 0.1, 20.0);
    proj[2][2]      = -1.0 / (20.0 - 0.1);
    proj[3][2]      = -0.1 / (20.0 - 0.1);

    // Select right half (x in [0, 1] -> NDC x in [0.0, 1.0])
    SelectionFrustum    frustum(proj * view, glm::dvec2(0.0, -1.0), glm::dvec2(1.0, 1.0));
    VoxelAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());

    auto subObj   = picker.pickFrustum(frustum, *asset, RectSelectionContainment::Include);
    auto voxelSub = std::dynamic_pointer_cast<VoxelSubObjectSelection>(subObj);
    REQUIRE(voxelSub != nullptr);
    CHECK_FALSE(voxelSub->isEmpty());
    CHECK(voxelSub->contains(glm::ivec3(1500, 1000, 1000)));
    CHECK_FALSE(voxelSub->contains(glm::ivec3(500, 1000, 1000)));
}
#endif
