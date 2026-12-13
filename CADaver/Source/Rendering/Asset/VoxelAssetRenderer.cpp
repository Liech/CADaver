#include "VoxelAssetRenderer.h"

#include "Database/Asset/Geometry/VoxelAsset.h"
#include "Database/Asset/Resource/ColorTableResource.h"
#include "Database/Preferences/SVOPreferences.h"
#include "Database/Project.h"
#include "Database/Selection/Selection.h"
#include "Database/Selection/SelectionEntry.h"
#include "Database/Selection/VoxelSubObjectSelection.h"
#include "Execution/GatedDatabase.h"
#include "Rendering/Renderer.h"

#include <cstdint>

VoxelAssetRenderer::VoxelAssetRenderer() {}

VoxelAssetRenderer::VoxelAssetRenderer(std::shared_ptr<const VoxelAsset> assetInput)
  : asset(std::move(assetInput))
{
}

VoxelAssetRenderer::~VoxelAssetRenderer()
{
    raycastRenderer.reset();
    selectionRaycastRenderer.reset();
    tetraRaycastRenderer.reset();
}

void VoxelAssetRenderer::setAsset(const std::shared_ptr<const Asset>& newAsset)
{
    asset = std::dynamic_pointer_cast<const VoxelAsset>(newAsset);
    dirty = true;
}

void VoxelAssetRenderer::updateSelectionRaycast(Renderer& renderer)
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

void VoxelAssetRenderer::syncColorTable(Renderer& renderer, bool forceUpload)
{
    const Project& project = renderer.getProject();
    auto           linked  = std::dynamic_pointer_cast<const ColorTableResource>(project.getLinkedAsset(asset->getId(), "ColorTable"));

    bool           active   = linked && linked->getVisible() && !linked->getColorTable().isEmpty();
    CADacomb::GUID guid     = active ? linked->getId() : CADacomb::GUID();
    size_t         revision = active ? linked->getRevision() : 0;

    if (!forceUpload && active == lastColorTableActive && guid == lastColorTableGuid && revision == lastColorTableRevision)
    {
        return;
    }

    lastColorTableActive   = active;
    lastColorTableGuid     = guid;
    lastColorTableRevision = revision;

    if (raycastRenderer)
    {
        if (active)
        {
            raycastRenderer->setColorTable(linked->getColorTable());
        }
        else
        {
            raycastRenderer->clearColorTable();
        }
    }

    if (tetraRaycastRenderer)
    {
        if (active)
        {
            tetraRaycastRenderer->setColorTable(linked->getColorTable());
        }
        else
        {
            tetraRaycastRenderer->clearColorTable();
        }
    }
}

void VoxelAssetRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& worldSceneData)
{
    if (!asset || !asset->hasSVO())
    {
        return;
    }

    Polyglot::Node svoPrefRes = gatedDatabase.execute({
      {    "type", "GetSVOPreferences" },
      { "version",                   1 }
    });
    SVOPreferences svoPrefs;
    if (svoPrefRes.contains("preferences"))
    {
        svoPrefs.fromNode(svoPrefRes["preferences"]);
    }

    int  renderMode      = svoPrefs.getRenderMode();
    bool forceColorTable = false;
    if (renderMode != lastRenderMode)
    {
        lastRenderMode  = renderMode;
        dirty           = true;
        forceColorTable = true;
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
            forceColorTable      = true;
        }

        if (dirty || asset->getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter())
        {
            if (asset->getDatatype() == CADacomb::Datatype::UInt8)
            {
                tetraRaycastRenderer->uploadSVO(asset->getUInt8SVO(), asset->getAABB(), 4u);
            }
            else
            {
                tetraRaycastRenderer->uploadSVO(asset->getSVO(), asset->getAABB(), 4u);
            }
            dirty              = false;
            lastRevision       = asset->getRevision();
            lastRebuildCounter = svoPrefs.getRebuildCounter();
        }

        syncColorTable(renderer, forceColorTable);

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
        forceColorTable = true;
    }

    updateSelectionRaycast(renderer);

    if (dirty || asset->getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter())
    {
        if (asset->getDatatype() == CADacomb::Datatype::UInt8)
        {
            raycastRenderer->uploadSVO(asset->getUInt8SVO());
        }
        else
        {
            raycastRenderer->uploadSVO(asset->getSVO());
        }
        dirty              = false;
        lastRevision       = asset->getRevision();
        lastRebuildCounter = svoPrefs.getRebuildCounter();
    }

    syncColorTable(renderer, forceColorTable);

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

void VoxelAssetRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage&, const Vulcant::Toolkit::SceneData&) {}
