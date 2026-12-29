#include "Geometry/Sdf/CurveSdfAsset.h"
#include <functional>
#include <map>

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/CAD/Curve/SplineSampler.h"
#include "CADacomb/Math/Formula/Formula.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Geometry/Curve/CurveAsset.h"
#include "Geometry/Curve/CurveTargetPort.h"
#include "Geometry/Curve/SplitCurveAsset.h"
#include "Geometry/Sdf/Ports/SdfAddPort.h"
#include "Geometry/Sdf/Ports/SdfIntersectPort.h"
#include "Geometry/Sdf/Ports/SdfSourcePort.h"
#include "Geometry/Sdf/Ports/SdfSubtractPort.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Gradient/GradientTargetPort.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Resources/Number/NumberTargetPort.h"
#include "Resources/Number/TimeNumberAsset.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>
#include <iomanip>
#include <sstream>
#include <utility>

namespace
{
    struct SampledCurveFrame
    {
        glm::dvec3 point;
        glm::dvec3 right;
        glm::dvec3 up;
        double     arcLength = 0.0;
    };

    struct SampledCurveData
    {
        std::vector<SampledCurveFrame> frames;
        double                         length      = 0.0;
        double                         globalStart = 0.0;
    };

    std::vector<std::pair<CADacomb::CAD::SplineSampler, glm::dmat4>> collectLinkedCurves(const CurveSdfAsset& asset, const Project& project)
    {
        std::vector<std::pair<CADacomb::CAD::SplineSampler, glm::dmat4>> curves;
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>          graph = project.getSceneGraph().lock();
        if (!graph)
        {
            return curves;
        }

        std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> curveSources;
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(asset.getId()))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
            {
                continue;
            }

            CADacomb::GUID myPortId;
            CADacomb::GUID otherNodeId;
            if (conn->getParentNodeId() == asset.getId())
            {
                myPortId    = conn->getParentPortId();
                otherNodeId = conn->getChildNodeId();
            }
            else if (conn->getChildNodeId() == asset.getId())
            {
                myPortId    = conn->getChildPortId();
                otherNodeId = conn->getParentNodeId();
            }
            else
            {
                continue;
            }

            auto myPort = asset.getPort(myPortId).lock();
            if (!myPort || myPort->getType() != "Curve")
            {
                continue;
            }

            std::shared_ptr<const Asset> otherAsset = project.getAsset(otherNodeId);
            if (otherAsset)
            {
                curveSources.emplace_back(otherAsset->getId().toString(), otherAsset);
            }
        }

        std::sort(curveSources.begin(), curveSources.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

        for (const auto& entry : curveSources)
        {
            if (auto curveAsset = std::dynamic_pointer_cast<const CurveAsset>(entry.second))
            {
                if (curveAsset->getSampler().getLength() > 0.0)
                {
                    curves.emplace_back(curveAsset->getSampler(), curveAsset->getWorldTransform());
                }
            }
            else if (auto splitAsset = std::dynamic_pointer_cast<const SplitCurveAsset>(entry.second))
            {
                glm::dmat4 sourceWorld = splitAsset->resolveSourceWorldTransform(project);
                for (const CADacomb::CAD::SplineSampler& subCurve : splitAsset->evaluateCurves(project))
                {
                    if (subCurve.getLength() > 0.0)
                    {
                        curves.emplace_back(subCurve, sourceWorld);
                    }
                }
            }
        }

        return curves;
    }

    SampledCurveData sampleCurveFrames(const CADacomb::CAD::SplineSampler& sampler, const glm::dmat4& toLocal, size_t sampleCount)
    {
        SampledCurveData data;
        double           samplerLen = sampler.getLength();
        if (samplerLen <= 1e-9 || sampleCount < 2)
        {
            return data;
        }

        std::vector<glm::dvec3> points;
        points.reserve(sampleCount);
        for (size_t i = 0; i < sampleCount; i++)
        {
            double     progress = static_cast<double>(i) / static_cast<double>(sampleCount - 1);
            glm::dvec3 p        = glm::dvec3(toLocal * sampler.getTransform(progress)[3]);
            points.push_back(p);
        }

        std::vector<glm::dvec3> tangents(sampleCount, glm::dvec3(1.0, 0.0, 0.0));
        for (size_t i = 0; i < sampleCount; i++)
        {
            glm::dvec3 d;
            if (i == 0)
            {
                d = points[1] - points[0];
            }
            else if (i + 1 == sampleCount)
            {
                d = points[i] - points[i - 1];
            }
            else
            {
                d = points[i + 1] - points[i - 1];
            }
            double len = glm::length(d);
            if (len > 1e-9)
            {
                tangents[i] = d / len;
            }
            else if (i > 0)
            {
                tangents[i] = tangents[i - 1];
            }
        }

        glm::dvec3 upHint = (std::abs(tangents[0].y) < 0.9) ? glm::dvec3(0.0, 1.0, 0.0) : glm::dvec3(1.0, 0.0, 0.0);
        glm::dvec3 right  = glm::normalize(glm::cross(tangents[0], upHint));
        glm::dvec3 up     = glm::normalize(glm::cross(right, tangents[0]));

        data.frames.reserve(sampleCount);
        double accumLen = 0.0;
        for (size_t i = 0; i < sampleCount; i++)
        {
            if (i > 0)
            {
                accumLen += glm::length(points[i] - points[i - 1]);
                // Parallel transport (rotation-minimizing frame) to avoid Frenet flips at inflection points.
                glm::dvec3 tPrev = tangents[i - 1];
                glm::dvec3 tCurr = tangents[i];
                glm::dvec3 axis  = glm::cross(tPrev, tCurr);
                double     sinA  = glm::length(axis);
                if (sinA > 1e-9)
                {
                    axis        = axis / sinA;
                    double cosA = std::clamp(glm::dot(tPrev, tCurr), -1.0, 1.0);
                    right       = right * cosA + glm::cross(axis, right) * sinA + axis * glm::dot(axis, right) * (1.0 - cosA);
                }
                right       = right - tCurr * glm::dot(right, tCurr);
                double rLen = glm::length(right);
                right       = (rLen > 1e-9) ? (right / rLen) : glm::normalize(glm::cross(tCurr, (std::abs(tCurr.y) < 0.9) ? glm::dvec3(0.0, 1.0, 0.0) : glm::dvec3(1.0, 0.0, 0.0)));
                up          = glm::normalize(glm::cross(right, tCurr));
            }

            SampledCurveFrame frame;
            frame.point     = points[i];
            frame.right     = right;
            frame.up        = up;
            frame.arcLength = accumLen;
            data.frames.push_back(frame);
        }

        data.length = accumLen;
        return data;
    }
}

CurveSdfAsset::CurveSdfAsset()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<SdfSourcePort>());
    addPort(std::make_unique<SdfAddPort>());
    addPort(std::make_unique<SdfSubtractPort>());
    addPort(std::make_unique<SdfIntersectPort>());
    addPort(std::make_unique<NumberTargetPort>());
    addPort(std::make_unique<GradientTargetPort>());
    addPort(std::make_unique<CurveTargetPort>());

    CADacomb::Formula formula = sdf.getFormula();
    formula.setName("curveSdfFormula");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("output[0] = curveDistance - 0.15;");
    sdf.setFormula(formula);
}

CurveSdfAsset::~CurveSdfAsset() {}

std::string CurveSdfAsset::getType() const
{
    return "CurveSdf";
}

std::string CurveSdfAsset::getDescription() const
{
    return "Asset: CurveSdf\nPurpose: Formula-driven SDF along curves. SDF evaluated in the local frame of one or more linked curves (CurveAsset or SplitCurveAsset) using a formula, with optional "
           "Number and Gradient inputs.";
}

size_t CurveSdfAsset::getSizeInBytes() const
{
    const CADacomb::Formula& formula = sdf.getFormula();
    return sizeof(CurveSdfAsset) + formula.getName().size() + formula.getExpression().size() + formula.getHelper().size();
}

const CADacomb::Sdf& CurveSdfAsset::getSdf() const
{
    return sdf;
}

void CurveSdfAsset::setSdf(const CADacomb::Sdf& newSdf)
{
    sdf = newSdf;
    markModified();
}

const CADacomb::Formula& CurveSdfAsset::getFormula() const
{
    return sdf.getFormula();
}

void CurveSdfAsset::setFormula(const CADacomb::Formula& newFormula)
{
    sdf.setFormula(newFormula);
    markModified();
}

const CADacomb::AABB3& CurveSdfAsset::getAABB() const
{
    return sdf.getAABB();
}

void CurveSdfAsset::setAABB(const CADacomb::AABB3& newAabb)
{
    sdf.setAABB(newAabb);
    markModified();
}

size_t CurveSdfAsset::getSamplesPerCurve() const
{
    return samplesPerCurve;
}

void CurveSdfAsset::setSamplesPerCurve(size_t count)
{
    samplesPerCurve = std::clamp<size_t>(count, 2, 64);
    markModified();
}

double CurveSdfAsset::getSmoothBlend() const
{
    return smoothBlend;
}

void CurveSdfAsset::setSmoothBlend(double blend)
{
    smoothBlend = std::max(blend, 0.0);
    markModified();
}

double CurveSdfAsset::getPadding() const
{
    return padding;
}

void CurveSdfAsset::setPadding(double value)
{
    padding = std::max(value, 0.01);
    markModified();
}

double CurveSdfAsset::getSmoothness() const
{
    return sdf.getSmoothness();
}

void CurveSdfAsset::setSmoothness(double newSmoothness)
{
    sdf.setSmoothness(newSmoothness);
    markModified();
}

size_t CurveSdfAsset::countLinkedCurves(const Project& project) const
{
    return collectLinkedCurves(*this, project).size();
}

CADacomb::Sdf CurveSdfAsset::resolveSdf(const Project& project, double currentTime) const
{
    std::unordered_set<std::string> visited;
    CADacomb::Sdf                   resolved = resolveSdfInternal(project, currentTime, visited);
    resolved.setAABB(resolveCombinedAABB(project));
    return resolved;
}

CADacomb::Sdf CurveSdfAsset::resolveSdfInternal(const Project& project, double currentTime, std::unordered_set<std::string>& visited) const
{
    CADacomb::Sdf resolved(sdf.getFormula(), sdf.getAABB());
    std::string   myIdStr = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return resolved;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (graph)
    {
        std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> numberSources;
        std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> gradientSources;
        std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> addSdfChildren;
        std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> subtractSdfChildren;
        std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> intersectSdfChildren;

        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn)
            {
                continue;
            }

            if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
            {
                if (conn->getParentNodeId() == getId())
                {
                    std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
                    if (parentPort && parentPort->getType() == "Sdf")
                    {
                        std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
                        if (childAsset && (std::dynamic_pointer_cast<const SdfAsset>(childAsset) || std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset)))
                        {
                            if (parentPort->getClassName() == "SdfSubtractPort")
                            {
                                subtractSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                            }
                            else if (parentPort->getClassName() == "SdfIntersectPort")
                            {
                                intersectSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                            }
                            else
                            {
                                addSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                            }
                        }
                    }
                }
                continue;
            }

            if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
            {
                continue;
            }

            CADacomb::GUID myPortId    = (conn->getChildNodeId() == getId()) ? conn->getChildPortId() : conn->getParentPortId();
            CADacomb::GUID otherNodeId = (conn->getChildNodeId() == getId()) ? conn->getParentNodeId() : conn->getChildNodeId();

            std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(myPortId).lock();
            if (!myPort)
            {
                continue;
            }

            std::shared_ptr<const Asset> otherAsset = project.getAsset(otherNodeId);
            if (!otherAsset)
            {
                continue;
            }

            if (myPort->getType() == "Number")
            {
                numberSources.emplace_back(otherAsset->getId().toString(), otherAsset);
            }
            else if (myPort->getType() == "Gradient")
            {
                gradientSources.emplace_back(otherAsset->getId().toString(), otherAsset);
            }
        }

        auto sortByGuid = [](const auto& a, const auto& b) { return a.first < b.first; };
        std::sort(numberSources.begin(), numberSources.end(), sortByGuid);
        std::sort(gradientSources.begin(), gradientSources.end(), sortByGuid);
        std::sort(addSdfChildren.begin(), addSdfChildren.end(), sortByGuid);
        std::sort(subtractSdfChildren.begin(), subtractSdfChildren.end(), sortByGuid);
        std::sort(intersectSdfChildren.begin(), intersectSdfChildren.end(), sortByGuid);

        for (const auto& entry : numberSources)
        {
            if (auto constNum = std::dynamic_pointer_cast<const ConstantNumberAsset>(entry.second))
            {
                resolved.addNumber(constNum->getName(), constNum->getValue());
            }
            else if (auto timeNum = std::dynamic_pointer_cast<const TimeNumberAsset>(entry.second))
            {
                resolved.addNumber(timeNum->getName(), currentTime);
            }
        }

        for (const auto& entry : gradientSources)
        {
            if (auto grad = std::dynamic_pointer_cast<const GradientAsset>(entry.second))
            {
                resolved.addGradient(grad->getName(), grad->getGradient());
            }
        }

        glm::dmat4 myWorld        = getWorldTransform();
        auto       resolveChildFn = [&](const std::shared_ptr<const Asset>& childAsset, CADacomb::Sdf& outChildSdf) -> bool
        {
            if (visited.count(childAsset->getId().toString()) > 0)
            {
                return false;
            }
            if (auto childSdf = std::dynamic_pointer_cast<const SdfAsset>(childAsset))
            {
                outChildSdf = childSdf->resolveSdf(project, currentTime);
                outChildSdf.setSmoothness(childSdf->getSmoothness());
                outChildSdf.setEnabled(childSdf->getVisible());
                return true;
            }
            if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset))
            {
                outChildSdf = childCurveSdf->resolveSdfInternal(project, currentTime, visited);
                outChildSdf.setSmoothness(childCurveSdf->getSmoothness());
                outChildSdf.setEnabled(childCurveSdf->getVisible());
                return true;
            }
            return false;
        };

        for (const auto& entry : addSdfChildren)
        {
            CADacomb::Sdf childResolved;
            if (resolveChildFn(entry.second, childResolved))
            {
                resolved.addChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
            }
        }
        for (const auto& entry : subtractSdfChildren)
        {
            CADacomb::Sdf childResolved;
            if (resolveChildFn(entry.second, childResolved))
            {
                resolved.subtractChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
            }
        }
        for (const auto& entry : intersectSdfChildren)
        {
            CADacomb::Sdf childResolved;
            if (resolveChildFn(entry.second, childResolved))
            {
                resolved.intersectChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
            }
        }
    }

    auto       linkedCurves = collectLinkedCurves(*this, project);
    glm::dmat4 invMyWorld   = glm::inverse(getWorldTransform());

    std::vector<CADacomb::SdfCurveEntry> sampledCurves;
    sampledCurves.reserve(linkedCurves.size());
    double totalLength = 0.0;
    for (const auto& [sampler, curveWorld] : linkedCurves)
    {
        glm::dmat4       toLocal = invMyWorld * curveWorld;
        SampledCurveData sc      = sampleCurveFrames(sampler, toLocal, samplesPerCurve);
        if (sc.frames.size() >= 2 && sc.length > 1e-9)
        {
            CADacomb::SdfCurveEntry entry;
            entry.length      = sc.length;
            entry.globalStart = totalLength;
            entry.frames.reserve(sc.frames.size());
            for (const SampledCurveFrame& f : sc.frames)
            {
                CADacomb::SdfCurveFrame dst;
                dst.point     = f.point;
                dst.right     = f.right;
                dst.up        = f.up;
                dst.arcLength = f.arcLength;
                entry.frames.push_back(dst);
            }
            totalLength += sc.length;
            sampledCurves.push_back(std::move(entry));
        }
    }

    CADacomb::SdfCurveData curveData;
    curveData.setCurves(sampledCurves);
    curveData.setTotalLength(totalLength);
    curveData.setPadding(padding);
    curveData.setSmoothBlend(smoothBlend);
    curveData.setUserHelper(sdf.getFormula().getHelper());
    curveData.setUserExpression(sdf.getFormula().getExpression());
    resolved.setCurveData(curveData);

    visited.erase(myIdStr);
    return resolved;
}

CADacomb::AABB3 CurveSdfAsset::resolveCombinedAABB(const Project& project) const
{
    std::unordered_set<std::string> visited;
    return resolveCombinedAABBInternal(project, visited);
}

CADacomb::AABB3 CurveSdfAsset::resolveCombinedAABBInternal(const Project& project, std::unordered_set<std::string>& visited) const
{
    CADacomb::AABB3 childBounds = sdf.getAABB();
    std::string     myIdStr     = getId().toString();
    bool            inserted    = visited.insert(myIdStr).second;

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph          = project.getSceneGraph().lock();
    bool                                                    hasSdfChildren = false;
    if (inserted && graph)
    {
        glm::dmat4 invMyWorld = glm::inverse(getWorldTransform());
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Attach || conn->getParentNodeId() != getId())
            {
                continue;
            }

            std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
            if (!parentPort || parentPort->getClassName() != "SdfAddPort")
            {
                continue;
            }

            std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
            if (!childAsset || !childAsset->getVisible() || visited.count(childAsset->getId().toString()) > 0)
            {
                continue;
            }

            CADacomb::AABB3 cBounds;
            if (auto childSdf = std::dynamic_pointer_cast<const SdfAsset>(childAsset))
            {
                cBounds = childSdf->resolveCombinedAABB(project);
            }
            else if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset))
            {
                cBounds = childCurveSdf->resolveCombinedAABBInternal(project, visited);
            }
            else
            {
                continue;
            }

            hasSdfChildren  = true;
            glm::dmat4 toMe = invMyWorld * childAsset->getWorldTransform();
            glm::dvec3 cmin = cBounds.getMin();
            glm::dvec3 cmax = cBounds.getMax();
            for (int xi = 0; xi < 2; xi++)
            {
                for (int yi = 0; yi < 2; yi++)
                {
                    for (int zi = 0; zi < 2; zi++)
                    {
                        glm::dvec3 corner(xi == 0 ? cmin.x : cmax.x, yi == 0 ? cmin.y : cmax.y, zi == 0 ? cmin.z : cmax.z);
                        childBounds.expand(glm::dvec3(toMe * glm::dvec4(corner, 1.0)));
                    }
                }
            }
        }
    }

    if (inserted)
    {
        visited.erase(myIdStr);
    }

    auto linkedCurves = collectLinkedCurves(*this, project);
    if (linkedCurves.empty())
    {
        return childBounds;
    }

    glm::dmat4 invMyWorld = glm::inverse(getWorldTransform());
    glm::dvec3 bMin(1e30);
    glm::dvec3 bMax(-1e30);
    bool       hasPoints = false;

    for (const auto& [sampler, curveWorld] : linkedCurves)
    {
        glm::dmat4 toLocal = invMyWorld * curveWorld;
        double     len     = sampler.getLength();
        if (len <= 1e-9)
        {
            continue;
        }
        for (size_t i = 0; i < samplesPerCurve; i++)
        {
            double     progress = static_cast<double>(i) / static_cast<double>(samplesPerCurve - 1);
            glm::dvec3 p        = glm::dvec3(toLocal * sampler.getTransform(progress)[3]);
            bMin                = glm::min(bMin, p);
            bMax                = glm::max(bMax, p);
            hasPoints           = true;
        }
    }

    if (!hasPoints)
    {
        return childBounds;
    }

    glm::dvec3      pad(padding);
    CADacomb::AABB3 curveBounds(bMin - pad, bMax + pad);
    if (hasSdfChildren)
    {
        curveBounds.expand(childBounds);
    }
    return curveBounds;
}

std::vector<CADacomb::GUID> CurveSdfAsset::getLinkedInputAssetIds(const Project& project) const
{
    std::unordered_set<std::string> visited;
    std::vector<CADacomb::GUID>     ids;
    collectLinkedInputAssetIds(project, visited, ids);
    return ids;
}

void CurveSdfAsset::collectLinkedInputAssetIds(const Project& project, std::unordered_set<std::string>& visited, std::vector<CADacomb::GUID>& outIds) const
{
    std::string myIdStr = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn)
        {
            continue;
        }

        if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
        {
            if (conn->getParentNodeId() == getId())
            {
                std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
                if (parentPort && parentPort->getType() == "Sdf")
                {
                    std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
                    if (childAsset && visited.count(childAsset->getId().toString()) == 0)
                    {
                        outIds.push_back(childAsset->getId());
                        if (auto childSdf = std::dynamic_pointer_cast<const SdfAsset>(childAsset))
                        {
                            for (const CADacomb::GUID& nested : childSdf->getLinkedInputAssetIds(project))
                            {
                                if (visited.insert(nested.toString()).second)
                                {
                                    outIds.push_back(nested);
                                }
                            }
                        }
                        else if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset))
                        {
                            childCurveSdf->collectLinkedInputAssetIds(project, visited, outIds);
                        }
                    }
                }
            }
            continue;
        }

        if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId    = (conn->getParentNodeId() == getId()) ? conn->getParentPortId() : conn->getChildPortId();
        CADacomb::GUID otherNodeId = (conn->getParentNodeId() == getId()) ? conn->getChildNodeId() : conn->getParentNodeId();
        auto           myPort      = getPort(myPortId).lock();
        if (!myPort)
        {
            continue;
        }

        if (myPort->getType() == "Number" || myPort->getType() == "Gradient")
        {
            if (visited.insert(otherNodeId.toString()).second)
            {
                outIds.push_back(otherNodeId);
            }
        }
        else if (myPort->getType() == "Curve")
        {
            if (visited.insert(otherNodeId.toString()).second)
            {
                outIds.push_back(otherNodeId);
            }

            std::shared_ptr<const Asset> otherAsset = project.getAsset(otherNodeId);
            if (auto splitAsset = std::dynamic_pointer_cast<const SplitCurveAsset>(otherAsset))
            {
                for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& splitWeak : graph->getConnections(splitAsset->getId()))
                {
                    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> splitConn = splitWeak.lock();
                    if (!splitConn || splitConn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
                    {
                        continue;
                    }
                    CADacomb::GUID srcId = (splitConn->getParentNodeId() == splitAsset->getId()) ? splitConn->getChildNodeId() : splitConn->getParentNodeId();
                    if (visited.insert(srcId.toString()).second)
                    {
                        outIds.push_back(srcId);
                    }
                }
            }
        }
    }
}

nlohmann::json CurveSdfAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json         json   = Asset::toJson(resourceStore);
    const CADacomb::AABB3& bounds = sdf.getAABB();

    json["AssetData"] = {
        {         "Version",                                                           1 },
        {         "Formula",                                   sdf.getFormula().toJson() },
        {       "BoundsMin", { bounds.getMin().x, bounds.getMin().y, bounds.getMin().z } },
        {       "BoundsMax", { bounds.getMax().x, bounds.getMax().y, bounds.getMax().z } },
        { "SamplesPerCurve",                                             samplesPerCurve },
        {     "SmoothBlend",                                                 smoothBlend },
        {         "Padding",                                                     padding },
        {      "Smoothness",                                         sdf.getSmoothness() }
    };
    return json;
}

void CurveSdfAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    sdf.setFormula(CADacomb::Formula::fromJson(assetData.at("Formula")));

    const nlohmann::json& minJson = assetData.at("BoundsMin");
    const nlohmann::json& maxJson = assetData.at("BoundsMax");
    sdf.setAABB(CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>())));

    samplesPerCurve = std::clamp<size_t>(assetData.at("SamplesPerCurve").get<size_t>(), 2, 64);
    smoothBlend     = std::max(assetData.at("SmoothBlend").get<double>(), 0.0);
    padding         = std::max(assetData.at("Padding").get<double>(), 0.01);
    sdf.setSmoothness(assetData.at("Smoothness").get<double>());
    markModified();
}

Polyglot::Node CurveSdfAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getFormula"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(sdf.getFormula().toJson()); });
    api["getAABB"]    = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          const CADacomb::AABB3&                bounds = sdf.getAABB();
          std::map<std::string, Polyglot::Node> result;
          result["min"] = Polyglot::Node(nlohmann::json::array({ bounds.getMin().x, bounds.getMin().y, bounds.getMin().z }));
          result["max"] = Polyglot::Node(nlohmann::json::array({ bounds.getMax().x, bounds.getMax().y, bounds.getMax().z }));
          return Polyglot::Node(result);
      });
    api["getSamplesPerCurve"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(samplesPerCurve)); });
    api["getSmoothBlend"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(smoothBlend); });
    api["getPadding"]         = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(padding); });
    api["getSmoothness"]      = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(sdf.getSmoothness()); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "CADacomb/Math/Interpolation/Gradient.h"
#include "Geometry/Curve/CurveSourcePort.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Gradient/GradientSourcePort.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CurveSdfAsset/EvaluatesCustomFormulaWithSplitCurveAndGradient")
{
    Project project;
    auto    graph = project.getSceneGraph().lock();
    REQUIRE(graph != nullptr);

    auto curveAsset = std::make_shared<CurveAsset>();
    curveAsset->setName("Spine");
    curveAsset->setCurveData(CurveKind::Polyline, { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(4.0, 0.0, 0.0) }, false, false);
    project.addAsset(curveAsset);

    auto splitAsset = std::make_shared<SplitCurveAsset>();
    splitAsset->setName("SpineSplit");
    splitAsset->setSplitMode(CADacomb::CAD::CurveSplitMode::FixedCount);
    splitAsset->setCount(2);
    project.addAsset(splitAsset);

    auto gradAsset = std::make_shared<GradientAsset>();
    gradAsset->setName("VertebraRadius");
    CADacomb::Interpolation::Gradient grad;
    grad.addStop(0.0, 0.4);
    grad.addStop(1.0, 0.2);
    gradAsset->setGradient(grad);
    project.addAsset(gradAsset);

    auto curveSdf = std::make_shared<CurveSdfAsset>();
    curveSdf->setName("Vertebrae");
    curveSdf->setSamplesPerCurve(4);
    curveSdf->setSmoothBlend(0.0);
    curveSdf->setPadding(0.6);
    CADacomb::Formula formula = curveSdf->getFormula();
    formula.setExpression("float r = VertebraRadius(globalProgress);\noutput[0] = max(curveDistance - r, abs(curveDistanceAlong - curveLength * 0.5) - curveLength * 0.35);");
    curveSdf->setFormula(formula);
    project.addAsset(curveSdf);

    REQUIRE(project.linkResource(curveAsset->getId(), splitAsset->getId(), "Curve"));
    REQUIRE(project.linkResource(splitAsset->getId(), curveSdf->getId(), "Curve"));
    REQUIRE(project.linkResource(curveSdf->getId(), gradAsset->getId(), "Gradient"));

    CHECK(curveSdf->countLinkedCurves(project) == 2);

    CADacomb::Sdf                 resolved = curveSdf->resolveSdf(project, 0.0);
    CADacomb::FormulaLuaEvaluator eval;
    std::string                   compileErr;
    REQUIRE(eval.compile(resolved.toStandaloneFormula(), compileErr));

    // Middle of first segment (x=1.0, globalProgress=0.25 -> radius=0.35): inside -> negative
    CHECK(eval.evaluateSingle3D(1.0, 0.0, 0.0) < -0.2);
    // Gap between the two segments (x=2.0, trimmed by 0.15*2=0.3 each side): outside -> positive
    CHECK(eval.evaluateSingle3D(2.0, 0.0, 0.0) > 0.2);
    // Middle of second segment (x=3.0, globalProgress=0.75 -> radius=0.25): inside -> negative
    CHECK(eval.evaluateSingle3D(3.0, 0.0, 0.0) < -0.15);
}

TEST_CASE("CurveSdfAsset/JsonRoundTrip")
{
    CADacomb::MemoryResourceStore store;
    CurveSdfAsset                 original;
    original.setName("CustomCurveSdf");
    original.setSamplesPerCurve(12);
    original.setSmoothBlend(0.08);
    original.setPadding(0.75);
    CADacomb::Formula f = original.getFormula();
    f.setExpression("output[0] = curveDistance - 0.25;");
    original.setFormula(f);

    nlohmann::json json = original.toJson(store);
    CurveSdfAsset  loaded;
    loaded.fromJson(json, store);

    CHECK(loaded.getName() == "CustomCurveSdf");
    CHECK(loaded.getSamplesPerCurve() == 12);
    CHECK(loaded.getSmoothBlend() == Catch::Approx(0.08));
    CHECK(loaded.getPadding() == Catch::Approx(0.75));
    CHECK(loaded.getFormula().getExpression() == "output[0] = curveDistance - 0.25;");
}
#endif
