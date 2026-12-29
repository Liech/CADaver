#include "Geometry/Curve/CurveAsset.h"
#include <cassert>
#include <functional>
#include <map>

#include "CADacomb/Geometry/CAD/Interface/Topology/Edge.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Wire.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Geometry/Curve/CurvePort.h"
#include "Geometry/Curve/CurveSourcePort.h"
#include <cassert>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <stdexcept>

CurveAsset::CurveAsset()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    std::unique_ptr<CurvePort> curvePort = std::make_unique<CurvePort>();
    curvePort->setName("Curve");
    curvePort->setSampler(sampler);
    addPort(std::move(curvePort));
    addPort(std::make_unique<CurveSourcePort>());
}

CurveAsset::~CurveAsset() {}

std::string CurveAsset::getType() const
{
    return "Curve";
}

std::string CurveAsset::getDescription() const
{
    return "Asset: Curve\nPurpose: Editable 3D curve or wire. Stores a line, polyline, rectangle, circle or freeform 3D spline curve. Usable as input for splitting, curve SDFs and CAD operations.";
}

CurveKind CurveAsset::getCurveKind() const
{
    return curveKind;
}

const std::vector<glm::dvec3>& CurveAsset::getControlPoints() const
{
    return controlPoints;
}

bool CurveAsset::isClosed() const
{
    return closed;
}

bool CurveAsset::isInterpolating() const
{
    return interpolate;
}

void CurveAsset::setCurveData(CurveKind kind, const std::vector<glm::dvec3>& points, bool newClosed, bool newInterpolate)
{
    curveKind     = kind;
    controlPoints = points;
    closed        = newClosed;
    interpolate   = newInterpolate;
    rebuildGeometry();
    markModified();
}

void CurveAsset::setControlPoints(const std::vector<glm::dvec3>& points)
{
    controlPoints = points;
    rebuildGeometry();
    markModified();
}

const std::vector<glm::dvec3>& CurveAsset::getSampledPoints() const
{
    return sampledPoints;
}

const std::shared_ptr<CADacomb::CAD::Shape>& CurveAsset::getCadShape() const
{
    return cadShape;
}

const CADacomb::CAD::SplineSampler& CurveAsset::getSampler() const
{
    return sampler;
}

const glm::vec3& CurveAsset::getLineColor() const
{
    return lineColor;
}

void CurveAsset::setLineColor(const glm::vec3& color)
{
    lineColor = color;
    markModified();
}

size_t CurveAsset::getSizeInBytes() const
{
    return sizeof(CurveAsset) + controlPoints.size() * sizeof(glm::dvec3) + sampledPoints.size() * sizeof(glm::dvec3);
}

std::string CurveAsset::KindToString(CurveKind kind)
{
    switch (kind)
    {
        case CurveKind::Line:
            return "Line";
        case CurveKind::Polyline:
            return "Polyline";
        case CurveKind::Rectangle:
            return "Rectangle";
        case CurveKind::Circle:
            return "Circle";
        case CurveKind::Spline:
            return "Spline";
        default:
            return "Polyline";
    }
}

CurveKind CurveAsset::KindFromString(const std::string& kindString)
{
    if (kindString == "Line")
    {
        return CurveKind::Line;
    }
    if (kindString == "Polyline")
    {
        return CurveKind::Polyline;
    }
    if (kindString == "Rectangle")
    {
        return CurveKind::Rectangle;
    }
    if (kindString == "Circle")
    {
        return CurveKind::Circle;
    }
    if (kindString == "Spline")
    {
        return CurveKind::Spline;
    }
    throw std::runtime_error("Unknown CurveKind: " + kindString);
}

void CurveAsset::rebuildGeometry()
{
    cadShape.reset();
    sampledPoints.clear();

    CADacomb::CAD::KernelSm kernel;
    const auto&             builder = kernel.getCurveBuilder();

    try
    {
        if (curveKind == CurveKind::Line && controlPoints.size() >= 2)
        {
            cadShape = std::shared_ptr<CADacomb::CAD::Shape>(builder.createLine(controlPoints[0], controlPoints[1]));
        }
        else if (curveKind == CurveKind::Polyline && controlPoints.size() >= 2)
        {
            cadShape = std::shared_ptr<CADacomb::CAD::Shape>(builder.createPolyline(controlPoints, closed));
        }
        else if (curveKind == CurveKind::Rectangle && controlPoints.size() >= 3)
        {
            glm::dvec3 origin = controlPoints[0];
            glm::dvec3 vX     = controlPoints[1] - origin;
            glm::dvec3 vY     = controlPoints[2] - origin;
            double     width  = glm::length(vX);
            double     height = glm::length(vY);
            if (width > 1e-8 && height > 1e-8)
            {
                cadShape = std::shared_ptr<CADacomb::CAD::Shape>(builder.createRectangle(origin, vX / width, vY / height, width, height));
            }
        }
        else if (curveKind == CurveKind::Circle && controlPoints.size() >= 3)
        {
            glm::dvec3 center = controlPoints[0];
            double     radius = glm::length(controlPoints[1] - center);
            glm::dvec3 normal = controlPoints[2] - center;
            if (radius > 1e-8 && glm::length(normal) > 1e-8)
            {
                cadShape = std::shared_ptr<CADacomb::CAD::Shape>(builder.createCircle(center, normal, radius));
            }
        }
        else if (curveKind == CurveKind::Spline && controlPoints.size() >= 2)
        {
            cadShape = std::shared_ptr<CADacomb::CAD::Shape>(builder.createSpline(controlPoints, interpolate, closed));
        }
    }
    catch (const std::exception&)
    {
        cadShape.reset();
    }

    if (const auto* edge = dynamic_cast<const CADacomb::CAD::Edge*>(cadShape.get()))
    {
        sampleEdge(*edge);
        sampler.build(*edge);
    }
    else if (const auto* wire = dynamic_cast<const CADacomb::CAD::Wire*>(cadShape.get()))
    {
        for (const auto& wireEdge : wire->getEdges())
        {
            sampleEdge(*wireEdge);
        }
        sampler.build(*wire);
    }
    else
    {
        sampledPoints = controlPoints;
        sampler       = CADacomb::CAD::SplineSampler();
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : getPorts())
    {
        if (auto curvePort = std::dynamic_pointer_cast<CurvePort>(port))
        {
            curvePort->setSampler(sampler);
        }
    }
}

void CurveAsset::sampleEdge(const CADacomb::CAD::Edge& edge)
{
    std::pair<double, double> range = edge.getParameterRange();
    double                    t0    = range.first;
    double                    t1    = range.second;

    if (edge.getCurveType() == CADacomb::CAD::CurveType::Line)
    {
        glm::dvec3 pStart = edge.evaluatePoint(t0);
        glm::dvec3 pEnd   = edge.evaluatePoint(t1);
        if (sampledPoints.empty() || glm::length(pStart - sampledPoints.back()) > 1e-9)
        {
            sampledPoints.push_back(pStart);
        }
        if (glm::length(pEnd - sampledPoints.back()) > 1e-9)
        {
            sampledPoints.push_back(pEnd);
        }
        return;
    }

    double edgeLen      = edge.getLength();
    double maxDeviation = std::max(edgeLen * 1e-4, 1e-4);
    size_t initialSpans = std::max<size_t>(32, controlPoints.size() * 16);
    if (edge.getCurveType() == CADacomb::CAD::CurveType::Circle)
    {
        initialSpans = 64;
    }

    double     tSpan = t1 - t0;
    double     prevT = t0;
    glm::dvec3 prevP = edge.evaluatePoint(t0);
    if (sampledPoints.empty() || glm::length(prevP - sampledPoints.back()) > 1e-9)
    {
        sampledPoints.push_back(prevP);
    }

    for (size_t i = 1; i <= initialSpans; i++)
    {
        double     currT = t0 + tSpan * (static_cast<double>(i) / static_cast<double>(initialSpans));
        glm::dvec3 currP = edge.evaluatePoint(currT);
        subdivideEdgeSpan(edge, prevT, prevP, currT, currP, maxDeviation, 5);
        prevT = currT;
        prevP = currP;
    }
}

void CurveAsset::subdivideEdgeSpan(const CADacomb::CAD::Edge& edge, double tA, const glm::dvec3& pA, double tB, const glm::dvec3& pB, double maxDeviation, int remainingDepth)
{
    if (remainingDepth > 0 && sampledPoints.size() < 4096)
    {
        double     tMid    = 0.5 * (tA + tB);
        glm::dvec3 pMid    = edge.evaluatePoint(tMid);
        glm::dvec3 chord   = pB - pA;
        double     chordL2 = glm::dot(chord, chord);
        double     dev     = 0.0;
        if (chordL2 > 1e-18)
        {
            double     proj = std::clamp(glm::dot(pMid - pA, chord) / chordL2, 0.0, 1.0);
            glm::dvec3 foot = pA + proj * chord;
            dev             = glm::length(pMid - foot);
        }
        else
        {
            dev = glm::length(pMid - pA);
        }

        if (dev > maxDeviation)
        {
            subdivideEdgeSpan(edge, tA, pA, tMid, pMid, maxDeviation, remainingDepth - 1);
            subdivideEdgeSpan(edge, tMid, pMid, tB, pB, maxDeviation, remainingDepth - 1);
            return;
        }
    }

    if (sampledPoints.empty() || glm::length(pB - sampledPoints.back()) > 1e-9)
    {
        sampledPoints.push_back(pB);
    }
}

nlohmann::json CurveAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json       = Asset::toJson(resourceStore);
    nlohmann::json pointsJson = nlohmann::json::array();
    for (const glm::dvec3& pt : controlPoints)
    {
        pointsJson.push_back({ pt.x, pt.y, pt.z });
    }

    json["AssetData"] = {
        {       "Version",                                         1 },
        {     "CurveKind",                   KindToString(curveKind) },
        { "ControlPoints",                                pointsJson },
        {        "Closed",                                    closed },
        {   "Interpolate",                               interpolate },
        {     "LineColor", { lineColor.x, lineColor.y, lineColor.z } }
    };
    return json;
}

Polyglot::Node CurveAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getCurveKind"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(KindToString(curveKind)); });
    api["getControlPoints"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          nlohmann::json pointsJson = nlohmann::json::array();
          for (const glm::dvec3& pt : controlPoints)
          {
              pointsJson.push_back({ pt.x, pt.y, pt.z });
          }
          return Polyglot::Node(pointsJson);
      });
    api["isClosed"]        = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(closed); });
    api["isInterpolating"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(interpolate); });
    api["getLineColor"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node
                                                                                  { return Polyglot::Node(nlohmann::json::array({ lineColor.x, lineColor.y, lineColor.z })); });
    return Polyglot::Node(api);
}

void CurveAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    CurveKind               kind = KindFromString(assetData.at("CurveKind").get<std::string>());
    std::vector<glm::dvec3> pts;
    for (const auto& ptJson : assetData.at("ControlPoints"))
    {
        pts.emplace_back(ptJson.at(0).get<double>(), ptJson.at(1).get<double>(), ptJson.at(2).get<double>());
    }

    bool                  isClosedFlag = assetData.at("Closed").get<bool>();
    bool                  isInterpFlag = assetData.at("Interpolate").get<bool>();
    const nlohmann::json& colorJson    = assetData.at("LineColor");
    lineColor                          = glm::vec3(colorJson.at(0).get<float>(), colorJson.at(1).get<float>(), colorJson.at(2).get<float>());

    setCurveData(kind, pts, isClosedFlag, isInterpFlag);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CurveAsset/SplineJsonRoundTrip")
{
    CurveAsset asset;
    asset.setName("CreatureSpine");
    asset.setCurveData(CurveKind::Spline, { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 2.0, 1.0), glm::dvec3(3.0, 1.5, 2.0), glm::dvec3(5.0, 3.0, 3.0) }, false, true);

    REQUIRE(asset.getCadShape() != nullptr);
    REQUIRE(asset.getSampledPoints().size() >= 10);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                j = asset.toJson(store);

    CurveAsset restored;
    restored.fromJson(j, store);
    CHECK(restored.getCurveKind() == CurveKind::Spline);
    CHECK(restored.getControlPoints().size() == 4);
    CHECK(restored.isInterpolating());
    CHECK_FALSE(restored.isClosed());
    CHECK(restored.getSampledPoints().size() == asset.getSampledPoints().size());
}
#endif
