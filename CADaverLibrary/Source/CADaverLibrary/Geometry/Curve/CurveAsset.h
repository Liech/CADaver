#pragma once

#include "CADacomb/Geometry/CAD/Curve/SplineSampler.h"
#include "Core/Database/Asset.h"
#include "Geometry/Curve/CurveKind.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

namespace CADacomb::CAD
{
    class Edge;
    class Shape;
}

// Headless asset storing an editable 3D curve or wire (line, polyline, rectangle, circle, or freeform 3D spline) backed by CADacomb::CAD::CurveBuilder.
class CurveAsset : public Asset
{
  public:
    CurveAsset();
    virtual ~CurveAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    CurveKind                      getCurveKind() const;
    const std::vector<glm::dvec3>& getControlPoints() const;
    bool                           isClosed() const;
    bool                           isInterpolating() const;
    void                           setCurveData(CurveKind kind, const std::vector<glm::dvec3>& points, bool closed, bool interpolate);
    void                           setControlPoints(const std::vector<glm::dvec3>& points);

    const std::vector<glm::dvec3>&               getSampledPoints() const;
    const std::shared_ptr<CADacomb::CAD::Shape>& getCadShape() const;
    const CADacomb::CAD::SplineSampler&          getSampler() const;

    const glm::vec3& getLineColor() const;
    void             setLineColor(const glm::vec3& color);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

    static std::string KindToString(CurveKind kind);
    static CurveKind   KindFromString(const std::string& kindString);

  private:
    void rebuildGeometry();
    void sampleEdge(const CADacomb::CAD::Edge& edge);
    void subdivideEdgeSpan(const CADacomb::CAD::Edge& edge, double tA, const glm::dvec3& pA, double tB, const glm::dvec3& pB, double maxDeviation, int remainingDepth);

    CurveKind                             curveKind = CurveKind::Polyline;
    std::vector<glm::dvec3>               controlPoints;
    std::vector<glm::dvec3>               sampledPoints;
    std::shared_ptr<CADacomb::CAD::Shape> cadShape;
    CADacomb::CAD::SplineSampler          sampler;
    glm::vec3                             lineColor   = glm::vec3(0.15f, 0.78f, 0.98f);
    bool                                  closed      = false;
    bool                                  interpolate = true;
};
