#include "Geometry/Sdf/CurveSdfAsset.h"

#include "CADacomb/Geometry/CAD/Curve/SplineSampler.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Geometry/Curve/CurveAsset.h"
#include "Geometry/Curve/SplitCurveAsset.h"
#include "Geometry/Curve/CurveTargetPort.h"
#include "Core/Database/Project.h"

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

    std::string makeGuidSuffix(const CADacomb::GUID& guid)
    {
        std::string raw = guid.toString();
        std::string out;
        out.reserve(8);
        for (char c : raw)
        {
            if (std::isalnum(static_cast<unsigned char>(c)))
            {
                out.push_back(c);
                if (out.size() >= 8)
                {
                    break;
                }
            }
        }
        return out.empty() ? "0" : out;
    }

    std::string replaceAll(std::string text, const std::string& from, const std::string& to)
    {
        size_t pos = 0;
        while ((pos = text.find(from, pos)) != std::string::npos)
        {
            text.replace(pos, from.size(), to);
            pos += to.size();
        }
        return text;
    }

    std::vector<std::pair<CADacomb::CAD::SplineSampler, glm::dmat4>> collectLinkedCurves(const CurveSdfAsset& asset, const Project& project)
    {
        std::vector<std::pair<CADacomb::CAD::SplineSampler, glm::dmat4>> curves;
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>          graph  = project.getSceneGraph().lock();
        std::shared_ptr<const CADacomb::SceneGraph::SceneNode>           myNode = graph ? graph->getNode(asset.getId()).lock() : nullptr;
        if (!graph || !myNode)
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

            auto myPort = myNode->getPort(myPortId).lock();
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
    CADacomb::Formula formula = getFormula();
    formula.setName("curveSdfFormula");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("output[0] = curveDistance - 0.15;");
    setFormula(formula);
}

CurveSdfAsset::~CurveSdfAsset() {}

std::string CurveSdfAsset::getType() const
{
    return "CurveSdf";
}

std::string CurveSdfAsset::getDescription() const
{
    return "Asset: CurveSdf\nPurpose: Formula-driven SDF along curves. SDF evaluated in the local frame of one or more linked curves (CurveAsset or SplitCurveAsset) using a formula, with optional Number and Gradient inputs.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> CurveSdfAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = SdfAsset::createPorts();
    ports.push_back(std::make_unique<CurveTargetPort>());
    return ports;
}

size_t CurveSdfAsset::getSizeInBytes() const
{
    return SdfAsset::getSizeInBytes() + sizeof(CurveSdfAsset) - sizeof(SdfAsset);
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
    if (visited.count(getId().toString()) > 0)
    {
        return getSdf();
    }

    CADacomb::Sdf resolved = SdfAsset::resolveSdfInternal(project, currentTime, visited);

    auto       linkedCurves = collectLinkedCurves(*this, project);
    glm::dmat4 invMyWorld   = glm::inverse(getWorldTransform());

    std::vector<SampledCurveData> sampledCurves;
    sampledCurves.reserve(linkedCurves.size());
    double totalLength = 0.0;
    for (const auto& [sampler, curveWorld] : linkedCurves)
    {
        glm::dmat4       toLocal = invMyWorld * curveWorld;
        SampledCurveData sc      = sampleCurveFrames(sampler, toLocal, samplesPerCurve);
        if (sc.frames.size() >= 2 && sc.length > 1e-9)
        {
            sc.globalStart = totalLength;
            totalLength += sc.length;
            sampledCurves.push_back(std::move(sc));
        }
    }

    std::string suffix     = makeGuidSuffix(getId());
    std::string bodyFn     = "_csdfBody_" + suffix;
    std::string smoothFn   = "_csdfSmoothMin_" + suffix;
    std::string userHelper = getFormula().getHelper();
    std::string userExpr   = getFormula().getExpression();

    userExpr = replaceAll(userExpr, "input[0]", "_p.x");
    userExpr = replaceAll(userExpr, "input[1]", "_p.y");
    userExpr = replaceAll(userExpr, "input[2]", "_p.z");
    userExpr = replaceAll(userExpr, "output[0]", "_curveOut");

    std::ostringstream helperOut;
    helperOut << std::fixed << std::setprecision(7);
    if (!userHelper.empty())
    {
        helperOut << userHelper << "\n\n";
    }

    if (smoothBlend > 0.0 && sampledCurves.size() > 1)
    {
        helperOut << "float " << smoothFn << "(float a, float b, float k)\n{\n";
        helperOut << "    float h = max(k - abs(a - b), 0.0) / k;\n";
        helperOut << "    return min(a, b) - h * h * k * 0.25;\n";
        helperOut << "}\n\n";
    }

    helperOut << "float " << bodyFn
              << "(float3 _p, float curveProgress, float curveDistanceAlong, float curveLength, float curveOffsetRight, float curveOffsetUp, float curveDistance, float globalProgress, float "
                 "curveIndex, float curveCount)\n{\n";
    helperOut << "    float _curveOut = 0.0;\n";
    {
        std::istringstream exprStream(userExpr);
        std::string        line;
        while (std::getline(exprStream, line))
        {
            helperOut << "    " << line << "\n";
        }
    }
    helperOut << "    return _curveOut;\n";
    helperOut << "}\n";

    std::ostringstream exprOut;
    exprOut << std::fixed << std::setprecision(7);
    exprOut << "float3 _p = float3(input[0], input[1], input[2]);\n";

    if (sampledCurves.empty())
    {
        exprOut << "output[0] = " << bodyFn << "(_p, 0.0, 0.0, 0.0, _p.x, _p.y, length(_p), 0.0, 0.0, 0.0);\n";
    }
    else
    {
        double invTotalLen = 1.0 / std::max(totalLength, 1e-6);
        double curveCountF = static_cast<double>(sampledCurves.size());

        exprOut << "float _result = 1e9;\n";
        exprOut << "float _hasResult = 0.0;\n";
        exprOut << "float3 _boxQ = float3(0.0, 0.0, 0.0);\n";
        exprOut << "float _boxDist = 0.0;\n";
        exprOut << "float _bestDistSq = 1e20;\n";
        exprOut << "float _bestDist = 0.0;\n";
        exprOut << "float _capsuleDist = 0.0;\n";
        exprOut << "float3 _bestPt = float3(0.0, 0.0, 0.0);\n";
        exprOut << "float _bestS = 0.0;\n";
        exprOut << "float3 _bestRight = float3(1.0, 0.0, 0.0);\n";
        exprOut << "float3 _bestUp = float3(0.0, 1.0, 0.0);\n";
        exprOut << "float _h = 0.0;\n";
        exprOut << "float3 _segPt = float3(0.0, 0.0, 0.0);\n";
        exprOut << "float3 _segDiff = float3(0.0, 0.0, 0.0);\n";
        exprOut << "float _segDistSq = 0.0;\n";
        exprOut << "float3 _rel = float3(0.0, 0.0, 0.0);\n";
        exprOut << "float3 _rAxis = float3(1.0, 0.0, 0.0);\n";
        exprOut << "float3 _uAxis = float3(0.0, 1.0, 0.0);\n";
        exprOut << "float _cVal = 0.0;\n";

        double padBound      = padding + smoothBlend;
        bool   useSmoothMin  = (smoothBlend > 0.0 && sampledCurves.size() > 1);
        for (size_t c = 0; c < sampledCurves.size(); c++)
        {
            const SampledCurveData& sc      = sampledCurves[c];
            double                  invLenC = 1.0 / std::max(sc.length, 1e-6);

            glm::dvec3 cMin = sc.frames.front().point;
            glm::dvec3 cMax = sc.frames.front().point;
            for (const SampledCurveFrame& frame : sc.frames)
            {
                cMin = glm::min(cMin, frame.point);
                cMax = glm::max(cMax, frame.point);
            }
            cMin -= glm::dvec3(padBound);
            cMax += glm::dvec3(padBound);

            exprOut << "_boxQ = max(float3(" << cMin.x << ", " << cMin.y << ", " << cMin.z << ") - _p, max(_p - float3(" << cMax.x << ", " << cMax.y << ", " << cMax.z
                    << "), float3(0.0, 0.0, 0.0)));\n";
            exprOut << "_boxDist = length(_boxQ);\n";
            if (useSmoothMin)
            {
                exprOut << "if (_boxDist <= 0.02)\n{\n";
            }
            else
            {
                exprOut << "if (_boxDist <= 0.02 && (_boxDist <= 0.0 || _boxDist < _result))\n{\n";
            }
            exprOut << "    _bestDistSq = 1e20;\n";
            for (size_t k = 0; k + 1 < sc.frames.size(); k++)
            {
                const SampledCurveFrame& fa    = sc.frames[k];
                const SampledCurveFrame& fb    = sc.frames[k + 1];
                glm::dvec3               ba    = fb.point - fa.point;
                double                   baDot = glm::dot(ba, ba);
                if (baDot <= 1e-12)
                {
                    continue;
                }
                double     invBaDot = 1.0 / baDot;
                double     ds       = fb.arcLength - fa.arcLength;
                glm::dvec3 dr       = fb.right - fa.right;
                glm::dvec3 du       = fb.up - fa.up;

                exprOut << "    _h = clamp(dot(_p - float3(" << fa.point.x << ", " << fa.point.y << ", " << fa.point.z << "), float3(" << ba.x << ", " << ba.y << ", " << ba.z << ")) * " << invBaDot
                        << ", 0.0, 1.0);\n";
                exprOut << "    _segPt = float3(" << fa.point.x << ", " << fa.point.y << ", " << fa.point.z << ") + float3(" << ba.x << ", " << ba.y << ", " << ba.z << ") * _h;\n";
                exprOut << "    _segDiff = _p - _segPt;\n";
                exprOut << "    _segDistSq = dot(_segDiff, _segDiff);\n";
                exprOut << "    if (_segDistSq < _bestDistSq)\n    {\n";
                exprOut << "        _bestDistSq = _segDistSq;\n";
                exprOut << "        _bestPt = _segPt;\n";
                exprOut << "        _bestS = " << fa.arcLength << " + " << ds << " * _h;\n";
                exprOut << "        _bestRight = float3(" << fa.right.x << ", " << fa.right.y << ", " << fa.right.z << ") + float3(" << dr.x << ", " << dr.y << ", " << dr.z << ") * _h;\n";
                exprOut << "        _bestUp = float3(" << fa.up.x << ", " << fa.up.y << ", " << fa.up.z << ") + float3(" << du.x << ", " << du.y << ", " << du.z << ") * _h;\n";
                exprOut << "    }\n";
            }

            exprOut << "    _bestDist = sqrt(_bestDistSq);\n";
            exprOut << "    _capsuleDist = _bestDist - " << padBound << ";\n";
            if (useSmoothMin)
            {
                exprOut << "    if (_capsuleDist <= 0.02)\n    {\n";
            }
            else
            {
                exprOut << "    if (_capsuleDist <= 0.02 && (_capsuleDist <= 0.0 || _capsuleDist < _result))\n    {\n";
            }
            exprOut << "        _rel = _p - _bestPt;\n";
            exprOut << "        _rAxis = _bestRight / max(length(_bestRight), 0.000001);\n";
            exprOut << "        _uAxis = _bestUp / max(length(_bestUp), 0.000001);\n";
            exprOut << "        _cVal = " << bodyFn << "(_p, _bestS * " << invLenC << ", _bestS, " << sc.length << ", dot(_rel, _rAxis), dot(_rel, _uAxis), _bestDist, (" << sc.globalStart
                    << " + _bestS) * " << invTotalLen << ", " << static_cast<double>(c) << ", " << curveCountF << ");\n";

            if (useSmoothMin)
            {
                exprOut << "        if (_hasResult > 0.5)\n        {\n";
                exprOut << "            _result = " << smoothFn << "(_result, _cVal, " << smoothBlend << ");\n";
                exprOut << "        }\n";
                exprOut << "        if (_hasResult <= 0.5)\n        {\n";
                exprOut << "            _result = min(_result, _cVal);\n";
                exprOut << "            _hasResult = 1.0;\n";
                exprOut << "        }\n";
            }
            else
            {
                exprOut << "        _result = min(_result, _cVal);\n";
                exprOut << "        _hasResult = 1.0;\n";
            }

            exprOut << "    }\n";
            exprOut << "    if (_capsuleDist > 0.02)\n    {\n";
            exprOut << "        if (_capsuleDist < _result)\n        {\n";
            exprOut << "            _result = _capsuleDist;\n";
            exprOut << "        }\n";
            exprOut << "    }\n";
            exprOut << "}\n";
            exprOut << "if (_boxDist > 0.02)\n{\n";
            exprOut << "    if (_boxDist < _result)\n    {\n";
            exprOut << "        _result = _boxDist;\n";
            exprOut << "    }\n";
            exprOut << "}\n";
        }

        exprOut << "output[0] = _result;\n";
    }

    CADacomb::Formula generated = resolved.getFormula();
    generated.setHelper(helperOut.str());
    generated.setExpression(exprOut.str());
    resolved.setFormula(generated);
    return resolved;
}

CADacomb::AABB3 CurveSdfAsset::resolveCombinedAABB(const Project& project) const
{
    auto linkedCurves = collectLinkedCurves(*this, project);
    if (linkedCurves.empty())
    {
        return SdfAsset::resolveCombinedAABB(project);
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
        return SdfAsset::resolveCombinedAABB(project);
    }

    glm::dvec3      pad(padding);
    CADacomb::AABB3 curveBounds(bMin - pad, bMax + pad);
    CADacomb::AABB3 childBounds = SdfAsset::resolveCombinedAABB(project);

    // Union with any attached CSG child bounds (without shrinking curveBounds).
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (graph)
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneNode> myNode = graph->getNode(getId()).lock();
        if (myNode)
        {
            for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
            {
                std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
                if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && conn->getParentNodeId() == getId())
                {
                    auto myPort = myNode->getPort(conn->getParentPortId()).lock();
                    if (myPort && myPort->getType() == "Sdf")
                    {
                        curveBounds.expand(childBounds);
                        break;
                    }
                }
            }
        }
    }

    return curveBounds;
}

std::vector<CADacomb::GUID> CurveSdfAsset::getLinkedInputAssetIds(const Project& project) const
{
    std::vector<CADacomb::GUID>     ids = SdfAsset::getLinkedInputAssetIds(project);
    std::unordered_set<std::string> seen;
    for (const CADacomb::GUID& id : ids)
    {
        seen.insert(id.toString());
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph  = project.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  myNode = graph ? graph->getNode(getId()).lock() : nullptr;
    if (!graph || !myNode)
    {
        return ids;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId    = (conn->getParentNodeId() == getId()) ? conn->getParentPortId() : conn->getChildPortId();
        CADacomb::GUID otherNodeId = (conn->getParentNodeId() == getId()) ? conn->getChildNodeId() : conn->getParentNodeId();
        auto           myPort      = myNode->getPort(myPortId).lock();
        if (!myPort || myPort->getType() != "Curve")
        {
            continue;
        }

        if (seen.insert(otherNodeId.toString()).second)
        {
            ids.push_back(otherNodeId);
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
                if (seen.insert(srcId.toString()).second)
                {
                    ids.push_back(srcId);
                }
            }
        }
    }

    return ids;
}

nlohmann::json CurveSdfAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json                  = SdfAsset::toJson(resourceStore);
    json["AssetData"]["SamplesPerCurve"] = samplesPerCurve;
    json["AssetData"]["SmoothBlend"]     = smoothBlend;
    json["AssetData"]["Padding"]         = padding;
    return json;
}

void CurveSdfAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    SdfAsset::fromJson(json, resourceStore);
    const nlohmann::json& assetData = json.at("AssetData");
    samplesPerCurve                 = std::clamp<size_t>(assetData.at("SamplesPerCurve").get<size_t>(), 2, 64);
    smoothBlend                     = std::max(assetData.at("SmoothBlend").get<double>(), 0.0);
    padding                         = std::max(assetData.at("Padding").get<double>(), 0.01);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "CADacomb/Math/Interpolation/Gradient.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Geometry/Curve/CurveSourcePort.h"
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
