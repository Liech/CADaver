#include "VoxelAsset1BitRenderer.h"

#include "Database/Asset/Geometry/VoxelAsset1Bit.h"
#include "Database/Preferences/SVOPreferences.h"
#include "Database/Selection/Selection.h"
#include "Database/Selection/SelectionEntry.h"
#include "Database/Selection/VoxelSubObjectSelection.h"
#include "Execution/GatedDatabase.h"
#include "Rendering/Renderer.h"

#include <cstdint>

VoxelAsset1BitRenderer::VoxelAsset1BitRenderer() {}

VoxelAsset1BitRenderer::VoxelAsset1BitRenderer(std::shared_ptr<const VoxelAsset1Bit> assetInput)
  : asset(std::move(assetInput))
{
}

VoxelAsset1BitRenderer::~VoxelAsset1BitRenderer()
{
    raycastRenderer.reset();
    selectionRaycastRenderer.reset();
    tetraRaycastRenderer.reset();
}

void VoxelAsset1BitRenderer::setAsset(const std::shared_ptr<const Asset>& newAsset)
{
    asset = std::dynamic_pointer_cast<const VoxelAsset1Bit>(newAsset);
    dirty = true;
}

void VoxelAsset1BitRenderer::updateSelectionRaycast(Renderer& renderer)
{
    const Selection& selection                = renderer.getSelection();
    size_t           currentSelectionRevision = selection.getRevision();

    if (currentSelectionRevision == lastSelectionRevision && !dirty)
    {
        return;
    }

    lastSelectionRevision   = currentSelectionRevision;
    hasSelectionRaycastData = false;

    const SelectionEntry* entry = selection.findEntry(asset->getId());
    if (!entry)
    {
        return;
    }

    for (const auto& subObj : entry->getSubObjects())
    {
        auto voxelSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(subObj);
        if (voxelSub && !voxelSub->isEmpty())
        {
            if (!selectionRaycastRenderer)
            {
                selectionRaycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
            }
            selectionRaycastRenderer->uploadSVO(voxelSub->getSVO());
            hasSelectionRaycastData = true;
            break;
        }
    }
}

void VoxelAsset1BitRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& worldSceneData)
{
    if (!asset || !asset->hasSVO())
    {
        return;
    }

    size_t currentStateRevision = gatedDatabase.getStateRevision();
    if (currentStateRevision != lastPrefsStateRevision)
    {
        lastPrefsStateRevision    = currentStateRevision;
        Polyglot::Node svoPrefRes = gatedDatabase.execute({
          {    "type", "GetSVOPreferences" },
          { "version",                   1 }
        });
        cachedSvoPrefs            = SVOPreferences();
        if (svoPrefRes.contains("preferences"))
        {
            cachedSvoPrefs.fromNode(svoPrefRes["preferences"]);
        }
    }
    const SVOPreferences& svoPrefs = cachedSvoPrefs;

    int renderMode = svoPrefs.getRenderMode();
    if (renderMode != lastRenderMode)
    {
        lastRenderMode = renderMode;
        dirty          = true;
        if (renderMode != 0)
        {
            raycastRenderer.reset();
            selectionRaycastRenderer.reset();
            hasSelectionRaycastData = false;
        }
        if (renderMode != 1)
        {
            tetraRaycastRenderer.reset();
        }
    }

    const glm::vec3 baseMeshColor(0.6f, 0.75f, 0.9f);
    uint32_t        maxDepth = (svoPrefs.getMaxDepth() > 0) ? static_cast<uint32_t>(svoPrefs.getMaxDepth()) : 0u;

    if (renderMode == 1)
    {
        if (!tetraRaycastRenderer)
        {
            tetraRaycastRenderer = std::make_unique<CADacomb::Render::SVOTetraRaycastRenderer>(renderer.getDevice());
            wobbleStartTime      = std::chrono::steady_clock::now();
            dirty                = true;
        }

        if (dirty || asset->getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter())
        {
            tetraRaycastRenderer->uploadSVO(asset->getSVO(), asset->getAABB(), 4u);
            dirty              = false;
            lastRevision       = asset->getRevision();
            lastRebuildCounter = svoPrefs.getRebuildCounter();
        }

        float elapsedSeconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - wobbleStartTime).count();
        tetraRaycastRenderer->deformSine(asset->getAABB(), elapsedSeconds, 0.08f);
        tetraRaycastRenderer->render(renderer.getColor(),
                                     renderer.getNormal(),
                                     renderer.getDepth(),
                                     worldSceneData,
                                     asset->getAABB(),
                                     asset->getWorldTransform(),
                                     baseMeshColor,
                                     static_cast<float>(svoPrefs.getMinPixelSize()),
                                     maxDepth);
        return;
    }

    if (!raycastRenderer)
    {
        raycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
        dirty           = true;
    }

    updateSelectionRaycast(renderer);

    if (dirty || asset->getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter())
    {
        raycastRenderer->uploadSVO(asset->getSVO());
        dirty              = false;
        lastRevision       = asset->getRevision();
        lastRebuildCounter = svoPrefs.getRebuildCounter();
    }

    if (hasSelectionRaycastData && selectionRaycastRenderer)
    {
        selectionRaycastRenderer->render(renderer.getColor(),
                                         renderer.getNormal(),
                                         renderer.getDepth(),
                                         worldSceneData,
                                         asset->getAABB(),
                                         asset->getWorldTransform(),
                                         glm::vec3(1.0f, 0.55f, 0.05f),
                                         static_cast<float>(svoPrefs.getMinPixelSize()),
                                         maxDepth);
    }

    raycastRenderer->render(renderer.getColor(),
                            renderer.getNormal(),
                            renderer.getDepth(),
                            worldSceneData,
                            asset->getAABB(),
                            asset->getWorldTransform(),
                            baseMeshColor,
                            static_cast<float>(svoPrefs.getMinPixelSize()),
                            maxDepth);
}

void VoxelAsset1BitRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage&, const Vulcant::Toolkit::SceneData&) {}
