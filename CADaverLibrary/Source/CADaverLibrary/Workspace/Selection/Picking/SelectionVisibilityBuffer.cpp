#include "Workspace/Selection/Picking/SelectionVisibilityBuffer.h"

#include "Workspace/Selection/Picking/SelectionFrustum.h"

#include <algorithm>
#include <cmath>
#include <limits>

SelectionVisibilityBuffer::SelectionVisibilityBuffer(int resolutionInput)
  : resolution(std::max(resolutionInput, 1))
  , depthBuffer(static_cast<size_t>(resolution) * static_cast<size_t>(resolution), std::numeric_limits<double>::max())
  , assetIdBuffer(static_cast<size_t>(resolution) * static_cast<size_t>(resolution), std::numeric_limits<uint32_t>::max())
  , subObjectIdBuffer(static_cast<size_t>(resolution) * static_cast<size_t>(resolution), 0)
{
}

SelectionVisibilityBuffer::~SelectionVisibilityBuffer() {}

double SelectionVisibilityBuffer::edgeFunction(const glm::dvec2& a, const glm::dvec2& b, const glm::dvec2& p)
{
    return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
}

void SelectionVisibilityBuffer::rasterizeTriangle(const SelectionFrustum& localFrustum, const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2, uint32_t assetIndex, size_t subObjectIndex)
{
    const glm::dmat4& mvp = localFrustum.getViewProjection();

    glm::dvec4 c0 = mvp * glm::dvec4(v0, 1.0);
    glm::dvec4 c1 = mvp * glm::dvec4(v1, 1.0);
    glm::dvec4 c2 = mvp * glm::dvec4(v2, 1.0);

    if (c0.w <= 1e-9 || c1.w <= 1e-9 || c2.w <= 1e-9)
    {
        return;
    }

    glm::dvec3 ndc0 = glm::dvec3(c0) / c0.w;
    glm::dvec3 ndc1 = glm::dvec3(c1) / c1.w;
    glm::dvec3 ndc2 = glm::dvec3(c2) / c2.w;

    const glm::dvec2& ndcMin = localFrustum.getNdcMin();
    const glm::dvec2& ndcMax = localFrustum.getNdcMax();
    double            spanX  = ndcMax.x - ndcMin.x;
    double            spanY  = ndcMax.y - ndcMin.y;
    if (spanX <= 1e-9 || spanY <= 1e-9)
    {
        return;
    }

    double     resD = static_cast<double>(resolution);
    glm::dvec2 p0(((ndc0.x - ndcMin.x) / spanX) * resD, ((ndc0.y - ndcMin.y) / spanY) * resD);
    glm::dvec2 p1(((ndc1.x - ndcMin.x) / spanX) * resD, ((ndc1.y - ndcMin.y) / spanY) * resD);
    glm::dvec2 p2(((ndc2.x - ndcMin.x) / spanX) * resD, ((ndc2.y - ndcMin.y) / spanY) * resD);

    double area = edgeFunction(p0, p1, p2);
    if (glm::abs(area) < 1e-9)
    {
        return;
    }

    int minX = std::max(0, static_cast<int>(std::floor(std::min({ p0.x, p1.x, p2.x }))));
    int maxX = std::min(resolution - 1, static_cast<int>(std::ceil(std::max({ p0.x, p1.x, p2.x }))));
    int minY = std::max(0, static_cast<int>(std::floor(std::min({ p0.y, p1.y, p2.y }))));
    int maxY = std::min(resolution - 1, static_cast<int>(std::ceil(std::max({ p0.y, p1.y, p2.y }))));

    double invArea = 1.0 / area;

    for (int y = minY; y <= maxY; y++)
    {
        for (int x = minX; x <= maxX; x++)
        {
            glm::dvec2 sample(static_cast<double>(x) + 0.5, static_cast<double>(y) + 0.5);
            double     w0 = edgeFunction(p1, p2, sample) * invArea;
            double     w1 = edgeFunction(p2, p0, sample) * invArea;
            double     w2 = edgeFunction(p0, p1, sample) * invArea;

            if (w0 < -1e-6 || w1 < -1e-6 || w2 < -1e-6)
            {
                continue;
            }

            double depth = w0 * ndc0.z + w1 * ndc1.z + w2 * ndc2.z;
            if (depth < -1.0 || depth > 1.0)
            {
                continue;
            }

            size_t pixelIdx = static_cast<size_t>(y) * static_cast<size_t>(resolution) + static_cast<size_t>(x);
            if (depth < depthBuffer[pixelIdx])
            {
                depthBuffer[pixelIdx]       = depth;
                assetIdBuffer[pixelIdx]     = assetIndex;
                subObjectIdBuffer[pixelIdx] = subObjectIndex;
            }
        }
    }
}

void SelectionVisibilityBuffer::setPixel(int x, int y, double depth, uint32_t assetIndex, size_t subObjectIndex)
{
    if (x < 0 || x >= resolution || y < 0 || y >= resolution || depth < -1.0 || depth > 1.0)
    {
        return;
    }

    size_t pixelIdx = static_cast<size_t>(y) * static_cast<size_t>(resolution) + static_cast<size_t>(x);
    if (depth < depthBuffer[pixelIdx])
    {
        depthBuffer[pixelIdx]       = depth;
        assetIdBuffer[pixelIdx]     = assetIndex;
        subObjectIdBuffer[pixelIdx] = subObjectIndex;
    }
}

int SelectionVisibilityBuffer::getResolution() const
{
    return resolution;
}

std::set<size_t> SelectionVisibilityBuffer::collectVisibleSubObjects(uint32_t assetIndex) const
{
    std::set<size_t> result;
    const size_t     pixelCount = assetIdBuffer.size();
    for (size_t i = 0; i < pixelCount; i++)
    {
        if (assetIdBuffer[i] == assetIndex)
        {
            result.insert(subObjectIdBuffer[i]);
        }
    }
    return result;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("SelectionVisibilityBuffer/OccludesBackTriangle")
{
    glm::dmat4 view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4 proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, 0.1, 20.0);
    proj[2][2]      = -1.0 / (20.0 - 0.1);
    proj[3][2]      = -0.1 / (20.0 - 0.1);

    SelectionFrustum          frustum(proj * view, glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0));
    SelectionVisibilityBuffer buffer(64);

    // Front triangle (z = 1.0) completely covers back triangle (z = -1.0)
    buffer.rasterizeTriangle(frustum, glm::dvec3(-1.0, -1.0, 1.0), glm::dvec3(1.0, -1.0, 1.0), glm::dvec3(0.0, 1.0, 1.0), 0, 10);
    buffer.rasterizeTriangle(frustum, glm::dvec3(-0.5, -0.5, -1.0), glm::dvec3(0.5, -0.5, -1.0), glm::dvec3(0.0, 0.5, -1.0), 0, 20);

    std::set<size_t> visible = buffer.collectVisibleSubObjects(0);
    CHECK(visible.count(10) == 1);
    CHECK(visible.count(20) == 0);
}
#endif
