#include "Resources/VectorGraphics/VectorGraphicsAssetLoader.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/VectorGraphics/Data/VectorBounds.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgReader.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Region/Rect/AABB2.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Resources/VectorGraphics/VectorGraphicsResource.h"

#include <memory>
#include <string>
#include <vector>

VectorGraphicsAssetLoader::VectorGraphicsAssetLoader() {}

VectorGraphicsAssetLoader::~VectorGraphicsAssetLoader() {}

std::shared_ptr<Asset> VectorGraphicsAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    CADacomb::ProgressBar bar(3, "Loading SVG vector graphics asset");

    std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
    bar.addProgress(1);

    if (bytes.empty() || bar.isCanceled())
    {
        return nullptr;
    }

    std::string content(bytes.begin(), bytes.end());
    auto        document = std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(CADacomb::VectorGraphics::SvgReader::loadFromString(content));
    bar.addProgress(1);

    if ((document->isEmpty() && !document->hasViewBox()) || bar.isCanceled())
    {
        return nullptr;
    }

    auto resource = std::make_shared<VectorGraphicsResource>();
    resource->setName(name);
    resource->setVectorGraphics(document);

    bar.addProgress(1);
    return resource;
}

std::vector<std::shared_ptr<Asset>> VectorGraphicsAssetLoader::loadBundle(const std::string& name, const Polyglot::Node& source) const
{
    std::shared_ptr<VectorGraphicsResource> resource = std::dynamic_pointer_cast<VectorGraphicsResource>(load(name, source));
    if (!resource)
    {
        return {};
    }

    auto rect = std::make_shared<RectRegionAsset>();
    rect->setName(name);

    const CADacomb::VectorGraphics::VectorGraphics& document = resource->getVectorGraphics();
    glm::dvec2                                      docSize(0.0, 0.0);
    if (document.hasViewBox())
    {
        docSize = document.getViewBoxSize();
    }
    else
    {
        CADacomb::VectorGraphics::VectorBounds bounds = document.computeBounds();
        if (bounds.isValid())
        {
            docSize = bounds.getSize();
        }
    }

    if (docSize.x > 1e-9 && docSize.y > 1e-9)
    {
        double aspect = docSize.x / docSize.y;
        rect->setBounds(AABB2(glm::dvec2(-aspect * 0.5, -0.5), glm::dvec2(aspect * 0.5, 0.5)));
    }

    return { rect, resource };
}
