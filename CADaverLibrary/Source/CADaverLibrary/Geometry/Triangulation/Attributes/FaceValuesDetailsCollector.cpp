#include "Geometry/Triangulation/Attributes/FaceValuesDetailsCollector.h"

#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"

FaceValuesDetailsCollector::FaceValuesDetailsCollector() {}

FaceValuesDetailsCollector::~FaceValuesDetailsCollector() {}

void FaceValuesDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& faceValues = static_cast<const FaceValuesResource&>(asset);
    target["faceCount"]    = faceValues.getFaceValueIndices().size();
    target["valueCount"]   = faceValues.getValues().size();
}
