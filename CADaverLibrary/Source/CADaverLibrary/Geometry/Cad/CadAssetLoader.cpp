#include "Geometry/Cad/CadAssetLoader.h"

#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Core/Util/ProgressBar.h"
#include "Geometry/Cad/CadAsset.h"
#include "Core/Utility/IOValueGrabber.h"

#include <sstream>
#include <vector>

CadAssetLoader::CadAssetLoader() {}

CadAssetLoader::~CadAssetLoader() {}

std::shared_ptr<Asset> CadAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    CADacomb::ProgressBar bar(3, "Loading STEP asset");

    CADacomb::CAD::KernelSm                            kernel;
    std::vector<std::unique_ptr<CADacomb::CAD::Shape>> shapes;

    if (IOValueGrabber::isFilePath(source))
    {
        bar.addProgress(1);
        shapes = kernel.getStepIO().loadStepFile(IOValueGrabber::grabFilePath(source));
    }
    else
    {
        std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
        bar.addProgress(1);
        if (!bytes.empty())
        {
            std::istringstream stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
            shapes = kernel.getStepIO().loadStepStream(stream);
        }
    }
    bar.addProgress(1);

    if (shapes.empty() || !shapes[0] || bar.isCanceled())
    {
        return nullptr;
    }

    auto asset = std::make_shared<CadAsset>();
    asset->setName(name);
    asset->setCadShape(std::move(shapes[0]));

    bar.addProgress(1);
    return asset;
}
