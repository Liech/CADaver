#include "Database/Selection/VoxelSubObjectSelection.h"

#include "Database/Selection/AnyTrueMergeStrategy.h"

#include <utility>

VoxelSubObjectSelection::VoxelSubObjectSelection()
  : selectionSvo(std::make_unique<CADacomb::SVO<bool>>(1, false, AnyTrueMergeStrategy::instance()))
{
}

VoxelSubObjectSelection::VoxelSubObjectSelection(uint32_t dimension)
  : selectionSvo(std::make_unique<CADacomb::SVO<bool>>(dimension > 0 ? dimension : 1, false, AnyTrueMergeStrategy::instance()))
{
}

VoxelSubObjectSelection::VoxelSubObjectSelection(std::unique_ptr<CADacomb::SVO<bool>> svo)
  : selectionSvo(std::move(svo))
{
    if (!selectionSvo)
    {
        selectionSvo = std::make_unique<CADacomb::SVO<bool>>(1, false, AnyTrueMergeStrategy::instance());
    }
    else
    {
        selectionSvo->setMergeStrategy(AnyTrueMergeStrategy::instance());
    }
}

VoxelSubObjectSelection::~VoxelSubObjectSelection() {}

std::string VoxelSubObjectSelection::getType() const
{
    return "Voxel";
}

std::shared_ptr<SubObjectSelection> VoxelSubObjectSelection::clone() const
{
    auto clonedSvo = std::make_unique<CADacomb::SVO<bool>>(selectionSvo->getDimension(), selectionSvo->getRaw(), selectionSvo->getFreeBlocks(), AnyTrueMergeStrategy::instance());
    return std::make_shared<VoxelSubObjectSelection>(std::move(clonedSvo));
}

bool VoxelSubObjectSelection::isEmpty() const
{
    const auto& raw = selectionSvo->getRaw();
    if (raw.empty())
    {
        return true;
    }

    const auto& root = raw[0];
    return !root.value && root.childPointer == 0xFFFFFFFF;
}

uint32_t VoxelSubObjectSelection::allocateBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks)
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

void VoxelSubObjectSelection::releaseBlock(CADacomb::PagedVector<CADacomb::SVONode<bool>>& dstNodes, std::vector<uint32_t>& freeBlocks, uint32_t blockStart)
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

void VoxelSubObjectSelection::copySubtree(const CADacomb::PagedVector<CADacomb::SVONode<bool>>& srcNodes,
                                          uint32_t                                              srcIndex,
                                          CADacomb::PagedVector<CADacomb::SVONode<bool>>&       dstNodes,
                                          std::vector<uint32_t>&                                freeBlocks,
                                          uint32_t                                              dstIndex)
{
    const CADacomb::SVONode<bool>& srcNode = srcNodes[srcIndex];
    if (srcNode.childPointer == 0xFFFFFFFF)
    {
        dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, srcNode.value };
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

void VoxelSubObjectSelection::combineSubtrees(const CADacomb::PagedVector<CADacomb::SVONode<bool>>& nodesA,
                                              uint32_t                                              indexA,
                                              const CADacomb::PagedVector<CADacomb::SVONode<bool>>& nodesB,
                                              uint32_t                                              indexB,
                                              CADacomb::PagedVector<CADacomb::SVONode<bool>>&       dstNodes,
                                              std::vector<uint32_t>&                                freeBlocks,
                                              uint32_t                                              dstIndex,
                                              bool                                                  isSubtract)
{
    const CADacomb::SVONode<bool>& nodeA   = nodesA[indexA];
    const CADacomb::SVONode<bool>& nodeB   = nodesB[indexB];
    bool                           isLeafA = (nodeA.childPointer == 0xFFFFFFFF);
    bool                           isLeafB = (nodeB.childPointer == 0xFFFFFFFF);

    if (!isSubtract)
    {
        if (isLeafA && nodeA.value)
        {
            dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, true };
            return;
        }
        if (isLeafB && nodeB.value)
        {
            dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, true };
            return;
        }
        if (isLeafA && !nodeA.value)
        {
            copySubtree(nodesB, indexB, dstNodes, freeBlocks, dstIndex);
            return;
        }
        if (isLeafB && !nodeB.value)
        {
            copySubtree(nodesA, indexA, dstNodes, freeBlocks, dstIndex);
            return;
        }
    }
    else
    {
        if (isLeafA && !nodeA.value)
        {
            dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, false };
            return;
        }
        if (isLeafB && nodeB.value)
        {
            dstNodes[dstIndex] = CADacomb::SVONode<bool>{ 0xFFFFFFFF, false };
            return;
        }
        if (isLeafB && !nodeB.value)
        {
            copySubtree(nodesA, indexA, dstNodes, freeBlocks, dstIndex);
            return;
        }
    }

    uint32_t childStart = allocateBlock(dstNodes, freeBlocks);
    bool     anyTrue    = false;
    bool     allLeaves  = true;
    bool     firstVal   = false;
    bool     allSame    = true;

    for (uint32_t i = 0; i < 8; i++)
    {
        uint32_t nextA = isLeafA ? indexA : (nodeA.childPointer + i);
        uint32_t nextB = isLeafB ? indexB : (nodeB.childPointer + i);
        combineSubtrees(nodesA, nextA, nodesB, nextB, dstNodes, freeBlocks, childStart + i, isSubtract);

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

void VoxelSubObjectSelection::merge(const SubObjectSelection& other)
{
    const auto* otherVoxel = dynamic_cast<const VoxelSubObjectSelection*>(&other);
    if (!otherVoxel || otherVoxel->isEmpty())
    {
        return;
    }

    if (isEmpty() || selectionSvo->getDimension() != otherVoxel->getDimension())
    {
        selectionSvo = std::make_unique<CADacomb::SVO<bool>>(
          otherVoxel->selectionSvo->getDimension(), otherVoxel->selectionSvo->getRaw(), otherVoxel->selectionSvo->getFreeBlocks(), AnyTrueMergeStrategy::instance());
        return;
    }

    CADacomb::PagedVector<CADacomb::SVONode<bool>> dstNodes;
    dstNodes.push_back(CADacomb::SVONode<bool>{ 0xFFFFFFFF, false });
    std::vector<uint32_t> freeBlocks;

    combineSubtrees(selectionSvo->getRaw(), 0, otherVoxel->selectionSvo->getRaw(), 0, dstNodes, freeBlocks, 0, false);
    selectionSvo = std::make_unique<CADacomb::SVO<bool>>(selectionSvo->getDimension(), std::move(dstNodes), std::move(freeBlocks), AnyTrueMergeStrategy::instance());
}

void VoxelSubObjectSelection::subtract(const SubObjectSelection& other)
{
    const auto* otherVoxel = dynamic_cast<const VoxelSubObjectSelection*>(&other);
    if (!otherVoxel || otherVoxel->isEmpty() || isEmpty() || selectionSvo->getDimension() != otherVoxel->getDimension())
    {
        return;
    }

    CADacomb::PagedVector<CADacomb::SVONode<bool>> dstNodes;
    dstNodes.push_back(CADacomb::SVONode<bool>{ 0xFFFFFFFF, false });
    std::vector<uint32_t> freeBlocks;

    combineSubtrees(selectionSvo->getRaw(), 0, otherVoxel->selectionSvo->getRaw(), 0, dstNodes, freeBlocks, 0, true);
    selectionSvo = std::make_unique<CADacomb::SVO<bool>>(selectionSvo->getDimension(), std::move(dstNodes), std::move(freeBlocks), AnyTrueMergeStrategy::instance());
}

nlohmann::json VoxelSubObjectSelection::toJson() const
{
    nlohmann::json regionsJson = nlohmann::json::array();
    selectionSvo->traverseLeaves(
      [&](const CADacomb::SVONode<bool>& node, const glm::ivec3& offset, uint32_t size, int)
      {
          if (node.value)
          {
              regionsJson.push_back({ offset.x, offset.y, offset.z, size });
          }
      });

    nlohmann::json jsonObject;
    jsonObject["Version"]   = 1;
    jsonObject["type"]      = getType();
    jsonObject["dimension"] = selectionSvo->getDimension();
    jsonObject["regions"]   = regionsJson;
    return jsonObject;
}

void VoxelSubObjectSelection::fromJson(const nlohmann::json& jsonObject)
{
    int      version   = jsonObject.at("Version").get<int>();
    uint32_t dimension = jsonObject.at("dimension").get<uint32_t>();
    selectionSvo       = std::make_unique<CADacomb::SVO<bool>>(dimension > 0 ? dimension : 1, false, AnyTrueMergeStrategy::instance());

    if (version == 1)
    {
        for (const auto& item : jsonObject.at("regions"))
        {
            glm::ivec3 offset(item.at(0).get<int>(), item.at(1).get<int>(), item.at(2).get<int>());
            uint32_t   size = item.at(3).get<uint32_t>();
            setRegion(offset, size, true);
        }
    }
}

uint32_t VoxelSubObjectSelection::getDimension() const
{
    return selectionSvo->getDimension();
}

const CADacomb::SVO<bool>& VoxelSubObjectSelection::getSVO() const
{
    return *selectionSvo;
}

void VoxelSubObjectSelection::setVoxel(const glm::ivec3& pos, bool selected)
{
    selectionSvo->setVoxel(pos, selected);
}

void VoxelSubObjectSelection::setRegion(const glm::ivec3& offset, uint32_t size, bool selected)
{
    if (size == 0)
    {
        return;
    }

    if (size == 1)
    {
        selectionSvo->setVoxel(offset, selected);
        return;
    }

    CADacomb::SVO<bool> block(size, selected, AnyTrueMergeStrategy::instance());
    selectionSvo->setSubSVO(offset, block);
}

bool VoxelSubObjectSelection::contains(const glm::ivec3& pos) const
{
    return selectionSvo->getVoxel(pos);
}

void VoxelSubObjectSelection::clear()
{
    uint32_t dimension = selectionSvo->getDimension();
    selectionSvo       = std::make_unique<CADacomb::SVO<bool>>(dimension, false, AnyTrueMergeStrategy::instance());
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxelSubObjectSelection/JsonRoundTripAndSingleVoxels")
{
    VoxelSubObjectSelection original(16);
    CHECK(original.isEmpty());

    original.setVoxel(glm::ivec3(2, 4, 6), true);
    original.setVoxel(glm::ivec3(10, 12, 14), true);

    CHECK(original.getType() == "Voxel");
    CHECK_FALSE(original.isEmpty());
    CHECK(original.contains(glm::ivec3(2, 4, 6)));
    CHECK(original.contains(glm::ivec3(10, 12, 14)));
    CHECK_FALSE(original.contains(glm::ivec3(0, 0, 0)));

    nlohmann::json serialized = original.toJson();

    VoxelSubObjectSelection restored;
    restored.fromJson(serialized);
    CHECK(restored.getDimension() == 16);
    CHECK(restored.contains(glm::ivec3(2, 4, 6)));
    CHECK(restored.contains(glm::ivec3(10, 12, 14)));

    restored.setVoxel(glm::ivec3(2, 4, 6), false);
    CHECK_FALSE(restored.contains(glm::ivec3(2, 4, 6)));
    CHECK(restored.contains(glm::ivec3(10, 12, 14)));

    restored.clear();
    CHECK(restored.isEmpty());
}

TEST_CASE("VoxelSubObjectSelection/HalfOf2048CubedRemainsCompactAndFast")
{
    VoxelSubObjectSelection halfVolume(2048);
    halfVolume.setRegion(glm::ivec3(0, 0, 0), 1024, true);
    halfVolume.setRegion(glm::ivec3(0, 0, 1024), 1024, true);
    halfVolume.setRegion(glm::ivec3(0, 1024, 0), 1024, true);
    halfVolume.setRegion(glm::ivec3(0, 1024, 1024), 1024, true);

    CHECK_FALSE(halfVolume.isEmpty());
    CHECK(halfVolume.contains(glm::ivec3(0, 0, 0)));
    CHECK(halfVolume.contains(glm::ivec3(1023, 2047, 2047)));
    CHECK_FALSE(halfVolume.contains(glm::ivec3(1024, 0, 0)));

    nlohmann::json serialized = halfVolume.toJson();
    CHECK(serialized.at("regions").size() == 4);

    VoxelSubObjectSelection subtractOne(2048);
    subtractOne.setRegion(glm::ivec3(0, 0, 0), 1024, true);
    halfVolume.subtract(subtractOne);
    CHECK_FALSE(halfVolume.contains(glm::ivec3(500, 500, 500)));
    CHECK(halfVolume.contains(glm::ivec3(500, 1500, 500)));
}
#endif
