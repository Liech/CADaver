#pragma once

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <set>
#include <vector>

class SelectionFrustum;

// Headless CPU depth and ID rasterization buffer for visible-surface rectangular selection.
class SelectionVisibilityBuffer final
{
  public:
    SelectionVisibilityBuffer(int resolutionInput = 256);
    virtual ~SelectionVisibilityBuffer();

    void             rasterizeTriangle(const SelectionFrustum& localFrustum, const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2, uint32_t assetIndex, size_t subObjectIndex);
    void             setPixel(int x, int y, double depth, uint32_t assetIndex, size_t subObjectIndex);
    int              getResolution() const;
    std::set<size_t> collectVisibleSubObjects(uint32_t assetIndex) const;

  private:
    static double edgeFunction(const glm::dvec2& a, const glm::dvec2& b, const glm::dvec2& p);

    int                   resolution = 256;
    std::vector<double>   depthBuffer;
    std::vector<uint32_t> assetIdBuffer;
    std::vector<size_t>   subObjectIdBuffer;
};
