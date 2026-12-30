#include "Viewport/CameraController.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Workspace/Preferences/CameraPreferences.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Region/RegionContentResolver.h"
#include "Vulcant/Interface/VulcantInputValue.h"
#include "Vulcant/Interface/VulcantWindow.h"
#include "Vulcant/Toolkit/Camera/ArcCam.h"
#include "Vulcant/Toolkit/Camera/Camera.h"
#include "Vulcant/Toolkit/Camera/Freecam.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"
#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"

#include <algorithm>
#include <memory>
#include <vector>

CameraController::CameraController() {}

CameraController::~CameraController() {}

void CameraController::setMode(int mode, Vulcant::VulcantWindow& window, const CameraPreferences& camPrefs, const glm::ivec2& resolution)
{
    glm::dvec3 eye      = camera ? camera->getEye() : glm::dvec3(0.0, 3.0, 5.0);
    glm::dvec3 target   = camera ? camera->getTarget() : glm::dvec3(0.0, 0.0, 0.0);
    glm::dvec3 up       = camera ? camera->getUp() : glm::dvec3(0.0, 1.0, 0.0);
    float      zNear    = camPrefs.getNearPlane();
    float      zFar     = camPrefs.getFarPlane();
    float      fov      = camPrefs.getFov();
    float      aspect   = camera ? camera->getAspect() : ((resolution.y > 0) ? static_cast<float>(resolution.x) / static_cast<float>(resolution.y) : 16.0f / 9.0f);
    double     speed    = static_cast<double>(camPrefs.getCameraSpeed());
    double     rotSpeed = camPrefs.getRotationSensitivity();

    if (mode == 1)
    {
        camera = std::make_unique<Vulcant::Toolkit::Freecam>(window, eye, target, up);
    }
    else
    {
        camera = std::make_unique<Vulcant::Toolkit::ArcCam>(window, eye, target, up);
    }

    currentCameraMode = mode;

    camera->setZNear(zNear);
    camera->setZFar(zFar);
    camera->setFov(fov);
    camera->setAspect(aspect);
    camera->setTranslationSensitivity(speed);
    camera->setRotationSensitivity(rotSpeed);
    camera->setOrthographic(camPrefs.isOrthographic());
}

int CameraController::getMode() const
{
    return currentCameraMode;
}

void CameraController::updateAspect(const glm::ivec2& resolution)
{
    if (camera && resolution.y > 0)
    {
        camera->setAspect(static_cast<float>(resolution.x) / static_cast<float>(resolution.y));
    }
}

void CameraController::tick(double delta)
{
    if (camera)
    {
        camera->tick(delta);
    }
}

void CameraController::keyEvent(const Vulcant::VulcantInputValue& key)
{
    if (camera)
    {
        camera->keyEvent(key);
    }
}

void CameraController::frameOnProject(GatedDatabase& gatedDatabase)
{
    std::unique_ptr<ProjectReadView>                        readView = gatedDatabase.getReadView();
    const Project&                                          project  = readView->getProject();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = project.getSceneGraph().lock();
    std::vector<CADacomb::GUID>                             ids      = graph ? graph->getAssets(project.getRootAssetId(), true) : std::vector<CADacomb::GUID>();
    CADacomb::AABB3                                         overallBounds;
    bool                                                    foundValidBounds = false;
    AssetRayPickerFactory                                   pickerFactory;

    for (const CADacomb::GUID& id : ids)
    {
        const Asset* asset = readView->tryGetAsset(id);
        if (!asset)
        {
            continue;
        }

        if (asset->getVisible())
        {
            auto picker = pickerFactory.create(asset->getType());
            if (picker)
            {
                picker->setProject(&project);
                CADacomb::AABB3 localBounds = picker->getAABB(*asset);
                if (localBounds.getMin().x <= localBounds.getMax().x)
                {
                    CADacomb::AABB3 worldBounds = localBounds.transformed(asset->getWorldTransform());
                    if (!foundValidBounds)
                    {
                        overallBounds    = worldBounds;
                        foundValidBounds = true;
                    }
                    else
                    {
                        overallBounds.expand(worldBounds);
                    }
                }
            }
        }

        if (graph)
        {
            for (const CADacomb::GUID& contentId : RegionContentResolver::getLinkedContentIds(*graph, *asset))
            {
                const Asset* content = readView->tryGetAsset(contentId);
                if (!content || !content->getVisible())
                {
                    continue;
                }

                CADacomb::AABB3 contentLocalBounds;
                bool            hasContentBounds = false;
                auto            contentPicker    = pickerFactory.create(content->getType());
                if (contentPicker)
                {
                    contentPicker->setProject(&project);
                    contentPicker->setRegion(asset->getId());
                    CADacomb::AABB3 pickedBounds = contentPicker->getAABB(*content);
                    if (pickedBounds.getMin().x <= pickedBounds.getMax().x)
                    {
                        contentLocalBounds = pickedBounds;
                        hasContentBounds   = true;
                    }
                }

                if (!hasContentBounds)
                {
                    auto hostPicker = pickerFactory.create(asset->getType());
                    if (hostPicker)
                    {
                        hostPicker->setProject(&project);
                        CADacomb::AABB3 hostBounds = hostPicker->getAABB(*asset);
                        if (hostBounds.getMin().x <= hostBounds.getMax().x)
                        {
                            contentLocalBounds = hostBounds;
                            hasContentBounds   = true;
                        }
                    }
                }

                if (hasContentBounds)
                {
                    CADacomb::AABB3 worldBounds = contentLocalBounds.transformed(asset->getWorldTransform());
                    if (!foundValidBounds)
                    {
                        overallBounds    = worldBounds;
                        foundValidBounds = true;
                    }
                    else
                    {
                        overallBounds.expand(worldBounds);
                    }
                }
            }
        }
    }

    if (foundValidBounds && camera)
    {
        CADacomb::AABB3 globalAABB = overallBounds;
        glm::dvec3      center     = globalAABB.getCenter();
        glm::dvec3      size       = globalAABB.getSize();
        double          maxDim     = std::max({ size.x, size.y, size.z });
        double          dist       = (maxDim > 1e-4) ? maxDim * 1.8 : 5.0;

        glm::dvec3 curDir = camera->getEye() - camera->getTarget();
        if (glm::length(curDir) > 1e-6)
        {
            curDir = glm::normalize(curDir);
        }
        else
        {
            curDir = glm::normalize(glm::dvec3(0.0, 3.0, 5.0));
        }

        camera->setTarget(center);
        camera->setEye(center + curDir * dist);
        if (camera->getZFar() < static_cast<float>(dist * 10.0))
        {
            camera->setZFar(static_cast<float>(dist * 50.0));
        }
    }
    else if (camera)
    {
        glm::dvec3 curDir = camera->getEye() - camera->getTarget();
        if (glm::length(curDir) > 1e-6)
        {
            curDir = glm::normalize(curDir);
        }
        else
        {
            curDir = glm::normalize(glm::dvec3(0.0, 3.0, 5.0));
        }

        camera->setTarget(glm::dvec3(0.0, 0.0, 0.0));
        camera->setEye(curDir * 5.0);
    }
}

void CameraController::setFocusPoint(const glm::dvec3& point)
{
    if (camera)
    {
        camera->setTarget(point);
    }
}

void CameraController::reset(const CameraPreferences& camPrefs, GatedDatabase& gatedDatabase)
{
    size_t assetCount = 0;
    {
        std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();
        assetCount                                = readView->getProject().getAssetCount();
    }

    if (assetCount > 0)
    {
        frameOnProject(gatedDatabase);
    }
    else if (camera)
    {
        camera->setTarget(glm::dvec3(0.0, 0.0, 0.0));
        camera->setEye(glm::dvec3(0.0, 3.0, 5.0));
        camera->setUp(glm::dvec3(0.0, 1.0, 0.0));
        camera->setZNear(camPrefs.getNearPlane());
        camera->setZFar(camPrefs.getFarPlane());
        camera->setFov(camPrefs.getFov());
    }
}

bool CameraController::isOrthographic() const
{
    return camera ? camera->isOrthographic() : false;
}

void CameraController::setOrthographic(bool ortho)
{
    if (camera)
    {
        camera->setOrthographic(ortho);
    }
}

void CameraController::toggleOrthographic()
{
    if (camera)
    {
        camera->setOrthographic(!camera->isOrthographic());
    }
}

Vulcant::Toolkit::Camera* CameraController::getCamera() const
{
    return camera.get();
}

Vulcant::Toolkit::SceneData CameraController::getSceneData() const
{
    if (camera)
    {
        return camera->getScene();
    }
    return Vulcant::Toolkit::SceneData{};
}
