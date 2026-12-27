#include "Cadaver.h"

#include "CADacomb/Geometry/SDF/SdfToSVOConverter.h"
#include "CADacomb/Geometry/SDF/SdfToTriangulationConverter.h"
#include "CADacombRender/SDFCompute/GpuSdfToSVOConverter.h"
#include "CADacombRender/SDFCompute/GpuSdfToTriangulationConverter.h"
#include "Camera/ViewController.h"
#include "Commands/CaptureScreenshotCommand.h"
#include "Core/Execution/ProjectReadView.h"
#include "Picking/ViewportPickingController.h"
#include "Rendering/Renderer.h"
#include "UI/Menu/TopMenu.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantInput.h"
#include "Vulcant/Interface/VulcantInputValue.h"
#include "Vulcant/Interface/VulcantWindow.h"
#include "Vulcant/Toolkit/Camera/Camera.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "Vulcant/VulcantV/VulcantVDevice.h"
#include "Vulcant/Wrapper/Window.h"
#include "Windows/App/Preferences/PreferencesWindow.h"
#include "Windows/App/Project/TaskNotificationModal.h"
#include "Workspace/Preferences/CameraPreferences.h"

#include <imgui.h>

void Cadaver::run()
{
    auto                              windowExtensions = Vulcant::Wrapper::Window::getVulkanExtensions();
    Vulcant::VulcantV::VulcantVDevice device(windowExtensions);
    {
        Cadaver app(device, glm::ivec2(1280, 720));
        auto&   window = app.getWindow();

        while (!window.isClosed() && !app.isQuitRequested())
        {
            window.tick();
        }
    }
}

Cadaver::Cadaver(Vulcant::VulcantDevice& deviceInput, const glm::ivec2& res)
  : device(deviceInput)
  , computeDevice(std::make_unique<Vulcant::VulcantV::VulcantVDevice>(std::vector<std::string>{}, false))
  , resolution(res)
{
    CADacomb::SdfToSVOConverter::setInstantiator([this]() -> std::unique_ptr<CADacomb::SdfToSVOConverter> { return std::make_unique<CADacomb::Render::GpuSdfToSVOConverter>(*computeDevice); });
    CADacomb::SdfToTriangulationConverter::setInstantiator([this]() -> std::unique_ptr<CADacomb::SdfToTriangulationConverter>
                                                           { return std::make_unique<CADacomb::Render::GpuSdfToTriangulationConverter>(*computeDevice); });

    window = device.createWindow(resolution, "CADaver");

    prepare();

    window->start([this](double delta) { onLogic(delta); }, [this]() { onRender(); }, [this](const glm::ivec2& newResolution) { onResize(newResolution); });
    window->getInput().setCallback([this](const Vulcant::VulcantInputValue& key) { onKey(key); });
}

Cadaver::~Cadaver()
{
    CADacomb::SdfToSVOConverter::resetInstantiator();
    CADacomb::SdfToTriangulationConverter::resetInstantiator();
}

void Cadaver::changeResolution(const glm::ivec2& newResolution)
{
    resolution = newResolution;
    if (viewController)
    {
        viewController->updateAspect(resolution);
    }
    if (renderer)
    {
        renderer->setResolution(resolution);
    }
}

Vulcant::VulcantWindow& Cadaver::getWindow()
{
    return *window;
}

bool Cadaver::isQuitRequested() const
{
    return quitRequested;
}

CadaverClient& Cadaver::getClient()
{
    return client;
}

void Cadaver::onLogic(double delta)
{
    client.getDefer().process();
    client.getCommandQueue().process(client.getGatedDatabase());

    if (viewController)
    {
        viewController->tick(delta);
    }

    renderImGui();
}

void Cadaver::onRender()
{
    if (!renderer || !window)
    {
        return;
    }

    Vulcant::Toolkit::SceneData sceneData{};
    if (viewController)
    {
        sceneData = viewController->getSceneData();
    }

    GatedDatabase&                   gatedDatabase = client.getGatedDatabase();
    std::unique_ptr<ProjectReadView> readView      = gatedDatabase.getReadView();
    renderer->render(sceneData, *readView, gatedDatabase.getSelection(), gatedDatabase.getPreferences());
}

void Cadaver::onResize(const glm::ivec2& newResolution)
{
    changeResolution(newResolution);
}

void Cadaver::onKey(const Vulcant::VulcantInputValue& key)
{
    if (key == Vulcant::VulcantInputValue::F && window && window->getInput().isPressed(Vulcant::VulcantInputValue::Control))
    {
        if (topMenu)
        {
            topMenu->focusSearchBar();
        }
        return;
    }

    if (ImGui::GetCurrentContext())
    {
        if (ImGui::GetIO().WantCaptureMouse)
        {
            if (key == Vulcant::VulcantInputValue::MouseWheelUp || key == Vulcant::VulcantInputValue::MouseWheelDown)
            {
                return;
            }
        }
        if (ImGui::GetIO().WantCaptureKeyboard || ImGui::GetIO().WantTextInput)
        {
            return;
        }
    }

    if (viewController)
    {
        viewController->keyEvent(key);
    }
}

void Cadaver::prepare()
{
    GatedDatabase& gatedDatabase = client.getGatedDatabase();
    Defer&         defer         = client.getDefer();
    UndoStack&     undoStack     = client.getUndoStack();

    gatedDatabase.setDispatchCallback([&defer](std::function<void()> task) { defer.defer(std::move(task)); });
    gatedDatabase.setErrorCallback(
      [this](const std::string& operationName, const std::string& errorMessage)
      {
          windows.open("TaskNotification");
          auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(windows.get("TaskNotification"));
          if (modal)
          {
              modal->setMessage("Operation '" + operationName + "' failed: " + errorMessage);
          }
      });
    gatedDatabase.setSuccessCallback(
      [this](const std::string& operationName)
      {
          if (operationName == "LoadAsset" && viewController)
          {
              viewController->resetView(client.getGatedDatabase());
          }
      });

    windows.setInput(gatedDatabase, defer);
    windows.setCommandQueue(client.getCommandQueue());
    windows.setSnapshotCache(client.getSnapshotCache());
    windows.open("Project");

    renderer = std::make_unique<Renderer>(device, *window, resolution);
    gatedDatabase.getCommandFactory().registerCommand("CaptureScreenshot", [this]() { return std::make_unique<CaptureScreenshotCommand>(*renderer); });

    topMenu           = std::make_unique<TopMenu>();
    pickingController = std::make_unique<ViewportPickingController>();

    PreferencesWindow preferencesWindow;
    preferencesWindow.load(gatedDatabase, defer);

    Polyglot::Node    camPrefRes = gatedDatabase.execute({
      {    "type", "GetCameraPreferences" },
      { "version",                      1 }
    });
    CameraPreferences cameraPreferences;
    if (camPrefRes.contains("preferences"))
    {
        cameraPreferences.fromNode(camPrefRes["preferences"]);
    }

    viewController = std::make_unique<ViewController>();
    viewController->setMode(cameraPreferences.getCameraMode(), *window, cameraPreferences, resolution);
    viewController->registerUIElements(topMenu->getUIElementFactory(), gatedDatabase, undoStack, windows);
    pickingController->registerUIElements(topMenu->getUIElementFactory(), gatedDatabase, undoStack, windows);
}

void Cadaver::renderImGui()
{
    if (!renderer)
    {
        return;
    }

    renderer->beginUiFrame();

    GatedDatabase& gatedDatabase = client.getGatedDatabase();
    Defer&         defer         = client.getDefer();
    UndoStack&     undoStack     = client.getUndoStack();

    client.refreshSnapshot();
    client.updateCommandRate();

    if (topMenu)
    {
        topMenu->render(gatedDatabase, undoStack, defer, windows, client.getCommandsPerSecond(), quitRequested);

        if (viewController)
        {
            size_t currentStateRevision = gatedDatabase.getStateRevision();
            if (currentStateRevision != lastCameraPrefsRevision)
            {
                lastCameraPrefsRevision                    = currentStateRevision;
                const CameraPreferences& cameraPreferences = client.getProjectSnapshot().getPreferences().getCameraPreferences();

                if (cameraPreferences.getCameraMode() != viewController->getMode())
                {
                    viewController->setMode(cameraPreferences.getCameraMode(), *window, cameraPreferences, resolution);
                }
                else if (Vulcant::Toolkit::Camera* cam = viewController->getCamera())
                {
                    cam->setZNear(cameraPreferences.getNearPlane());
                    cam->setZFar(cameraPreferences.getFarPlane());
                    cam->setFov(cameraPreferences.getFov());
                    cam->setTranslationSensitivity(static_cast<double>(cameraPreferences.getCameraSpeed()));
                    cam->setRotationSensitivity(cameraPreferences.getRotationSensitivity());
                    cam->setOrthographic(cameraPreferences.isOrthographic());
                }
            }
        }
    }

    if (viewController)
    {
        viewController->renderViewCube(resolution,
                                       gatedDatabase,
                                       [this](bool ortho)
                                       {
                                           Polyglot::Node    camPrefRes = client.getGatedDatabase().execute({
                                             {    "type", "GetCameraPreferences" },
                                             { "version",                      1 }
                                           });
                                           CameraPreferences prefs;
                                           if (camPrefRes.contains("preferences"))
                                           {
                                               prefs.fromNode(camPrefRes["preferences"]);
                                           }
                                           prefs.setOrthographic(ortho);
                                           Polyglot::Node command = {
                                               {        "type", "UpdateCameraPreferences" },
                                               {     "version",                         1 },
                                               { "preferences",            prefs.toJson() }
                                           };
                                           client.getDefer().defer([this, command]() { client.getGatedDatabase().execute(command); });
                                           if (viewController && viewController->getCamera())
                                           {
                                               viewController->getCamera()->setOrthographic(ortho);
                                           }
                                       });
    }

    pickingController->update(
      gatedDatabase, client.getCommandQueue(), defer, undoStack, windows, viewController->getCameraController(), viewController->getSceneData(), renderer->getCadExtrudePreviewState());

    windows.render();
}
