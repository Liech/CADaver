#include "Resources/VectorGraphics/VectorGraphicsDetailsCollector.h"

#include "Resources/VectorGraphics/VectorGraphicsAsset.h"

VectorGraphicsDetailsCollector::VectorGraphicsDetailsCollector() {}

VectorGraphicsDetailsCollector::~VectorGraphicsDetailsCollector() {}

void VectorGraphicsDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&                                     vecAsset = static_cast<const VectorGraphicsAsset&>(asset);
    const CADacomb::VectorGraphics::VectorGraphics& vg       = vecAsset.getVectorGraphics();
    target["elementCount"]                                   = vg.getElements().size();
    target["hasViewBox"]                                     = vg.hasViewBox();
    target["viewBoxWidth"]                                   = vg.getViewBoxSize().x;
    target["viewBoxHeight"]                                  = vg.getViewBoxSize().y;
    target["worldWidth"]                                     = vecAsset.getWorldSize().x;
    target["worldHeight"]                                    = vecAsset.getWorldSize().y;
}
