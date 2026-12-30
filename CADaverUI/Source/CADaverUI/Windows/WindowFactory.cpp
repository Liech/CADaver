#include "Windows/WindowFactory.h"

#include "Windows/App/About/AboutWindow.h"
#include "Windows/App/About/AssetsInfoWindow.h"
#include "Windows/App/About/CommandsInfoWindow.h"
#include "Windows/App/About/ConceptsInfoWindow.h"
#include "Windows/App/About/WindowsInfoWindow.h"
#include "Windows/App/Console/ConsoleWindow.h"
#include "Windows/App/Preferences/PreferencesWindow.h"
#include "Windows/App/ProgressWindow.h"
#include "Windows/App/ScriptWindow.h"
#include "Windows/App/TaskNotificationModal.h"
#include "Windows/Asset/ColorGradientEditWindow.h"
#include "Windows/Asset/ColorTableEditWindow.h"
#include "Windows/Asset/ConstantNumberEditWindow.h"
#include "Windows/Asset/CurveSdfEditWindow.h"
#include "Windows/Asset/GradientEditWindow.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SdfEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Asset/Specialized/BoxRegionEditWindow.h"
#include "Windows/Asset/Specialized/CollisionShapeEditWindow.h"
#include "Windows/Asset/Specialized/MaterialEditWindow.h"
#include "Windows/Asset/Specialized/RectRegionEditWindow.h"
#include "Windows/Asset/SplitCurveEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/Conversion/Cad/CadToStlConversionModal.h"
#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"
#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/Conversion/Cad/ConvertStlToCadWindow.h"
#include "Windows/Conversion/SdfToStlConversionModal.h"
#include "Windows/Conversion/SdfToSvoConversionModal.h"
#include "Windows/Conversion/Svo/StlToSvoConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.h"
#include "Windows/Generator/BaseShapeGeneratorWindow.h"
#include "Windows/Generator/FunctionAssetGeneratorWindow.h"
#include "Windows/Generator/LandscapeGeneratorWindow.h"
#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"
#include "Windows/Geometry/ClusterByNormalWindow.h"
#include "Windows/Geometry/ExtrudeCadFacesWindow.h"
#include "Windows/Geometry/SimplifyMeshWindow.h"
#include "Windows/LoadAssetWindow.h"
#include "Windows/ProjectExplorer/ProjectWindow.h"
#include "Windows/SaveAssetWindow.h"
#include "Windows/Window.h"

#include <algorithm>

WindowFactory::WindowFactory()
{
    registerWindows();
}

WindowFactory::~WindowFactory() {}

std::shared_ptr<Window> WindowFactory::create(const std::string& type) const
{
    auto it = creators.find(type);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }

    return nullptr;
}

std::vector<std::shared_ptr<Window>> WindowFactory::getAllWindows() const
{
    std::vector<std::shared_ptr<Window>> windows;
    for (const auto& name : registeredOrder)
    {
        auto it = creators.find(name);
        if (it != creators.end() && it->second)
        {
            auto win = it->second();
            if (win)
            {
                windows.push_back(std::move(win));
            }
        }
    }
    return windows;
}

void WindowFactory::registerWindow(const std::string& name, std::function<std::shared_ptr<Window>()> creator)
{
    if (std::find(registeredOrder.begin(), registeredOrder.end(), name) == registeredOrder.end())
    {
        registeredOrder.push_back(name);
    }
    creators[name] = std::move(creator);
}

void WindowFactory::registerWindows()
{
    registerWindow("About", []() { return std::make_shared<AboutWindow>(); });
    registerWindow("AssetsInfo", []() { return std::make_shared<AssetsInfoWindow>(); });
    registerWindow("CommandsInfo", []() { return std::make_shared<CommandsInfoWindow>(); });
    registerWindow("ConceptsInfo", []() { return std::make_shared<ConceptsInfoWindow>(); });
    registerWindow("WindowsInfo", []() { return std::make_shared<WindowsInfoWindow>(); });
    registerWindow("CadToStlConversion", []() { return std::make_shared<CadToStlConversionModal>(); });
    registerWindow("CadToSvoConversion", []() { return std::make_shared<CadToSvoConversionModal>(); });
    registerWindow("ConvertClusteringToCad", []() { return std::make_shared<ConvertClusteringToCadWindow>(); });
    registerWindow("ConvertStlToCad", []() { return std::make_shared<ConvertStlToCadWindow>(); });
    registerWindow("SdfToStlConversion", []() { return std::make_shared<SdfToStlConversionModal>(); });
    registerWindow("SdfToSvoConversion", []() { return std::make_shared<SdfToSvoConversionModal>(); });
    registerWindow("StlToSvoConversion", []() { return std::make_shared<StlToSvoConversionModal>(); });
    registerWindow("SvoToStlConversion", []() { return std::make_shared<SvoToStlConversionModal>(); });
    registerWindow("SvoToStlMarchingCubesConversion", []() { return std::make_shared<SvoToStlMarchingCubesConversionModal>(); });
    registerWindow("SvoToStlSurfaceNetsConversion", []() { return std::make_shared<SvoToStlSurfaceNetsConversionModal>(); });
    registerWindow("BaseShapeGenerator", []() { return std::make_shared<BaseShapeGeneratorWindow>(); });
    registerWindow("FunctionAssetGenerator", []() { return std::make_shared<FunctionAssetGeneratorWindow>(); });
    registerWindow("LandscapeGenerator", []() { return std::make_shared<LandscapeGeneratorWindow>(); });
    registerWindow("CalculateConnectedComponents", []() { return std::make_shared<CalculateConnectedComponentsWindow>(); });
    registerWindow("ClusterByNormal", []() { return std::make_shared<ClusterByNormalWindow>(); });
    registerWindow("ExtrudeCadFaces", []() { return std::make_shared<ExtrudeCadFacesWindow>(); });
    registerWindow("SimplifyMesh", []() { return std::make_shared<SimplifyMeshWindow>(); });
    registerWindow("LoadAsset", []() { return std::make_shared<LoadAssetWindow>(); });
    registerWindow("SaveAsset", []() { return std::make_shared<SaveAssetWindow>(); });
    registerWindow("Progress", []() { return std::make_shared<ProgressWindow>(); });
    registerWindow("Preferences", []() { return std::make_shared<PreferencesWindow>(); });
    registerWindow("TaskNotification", []() { return std::make_shared<TaskNotificationModal>(); });
    registerWindow("TextNoteEdit", []() { return std::make_shared<TextNoteEditWindow>(); });
    registerWindow("ColorTableEdit", []() { return std::make_shared<ColorTableEditWindow>(); });
    registerWindow("MaterialEdit", []() { return std::make_shared<MaterialEditWindow>(); });
    registerWindow("CollisionShapeEdit", []() { return std::make_shared<CollisionShapeEditWindow>(); });
    registerWindow("BoxRegionEdit", []() { return std::make_shared<BoxRegionEditWindow>(); });
    registerWindow("RectRegionEdit", []() { return std::make_shared<RectRegionEditWindow>(); });
    registerWindow("GradientEdit", []() { return std::make_shared<GradientEditWindow>(); });
    registerWindow("ColorGradientEdit", []() { return std::make_shared<ColorGradientEditWindow>(); });
    registerWindow("SplitCurveEdit", []() { return std::make_shared<SplitCurveEditWindow>(); });
    registerWindow("ConstantNumberEdit", []() { return std::make_shared<ConstantNumberEditWindow>(); });
    registerWindow("RigidBodyEdit", []() { return std::make_shared<RigidBodyEditWindow>(); });
    registerWindow("JointEdit", []() { return std::make_shared<JointEditWindow>(); });
    registerWindow("JointLimitEdit", []() { return std::make_shared<JointLimitEditWindow>(); });
    registerWindow("JointMotorEdit", []() { return std::make_shared<JointMotorEditWindow>(); });
    registerWindow("JointBreakEdit", []() { return std::make_shared<JointBreakEditWindow>(); });
    registerWindow("SdfEdit", []() { return std::make_shared<SdfEditWindow>(); });
    registerWindow("CurveSdfEdit", []() { return std::make_shared<CurveSdfEditWindow>(); });
    registerWindow("SoftBodyEdit", []() { return std::make_shared<SoftBodyEditWindow>(); });
    registerWindow("Script", []() { return std::make_shared<ScriptWindow>(); });
    registerWindow("Console", []() { return std::make_shared<ConsoleWindow>(); });
    registerWindow("Project", []() { return std::make_shared<ProjectWindow>(); });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("WindowFactory/DefaultRegisteredWindows")
{
    WindowFactory factory;
    CHECK(factory.create("UnknownWindow") == nullptr);
    CHECK(factory.create("About") != nullptr);
    CHECK(factory.create("AssetsInfo") != nullptr);
    CHECK(factory.create("CommandsInfo") != nullptr);
    CHECK(factory.create("ConceptsInfo") != nullptr);
    CHECK(factory.create("WindowsInfo") != nullptr);
    CHECK(factory.create("CadToStlConversion") != nullptr);
    CHECK(factory.create("CadToSvoConversion") != nullptr);
    CHECK(factory.create("ConvertClusteringToCad") != nullptr);
    CHECK(factory.create("SdfToStlConversion") != nullptr);
    CHECK(factory.create("SdfToSvoConversion") != nullptr);
    CHECK(factory.create("StlToSvoConversion") != nullptr);
    CHECK(factory.create("SvoToStlConversion") != nullptr);
    CHECK(factory.create("SvoToStlMarchingCubesConversion") != nullptr);
    CHECK(factory.create("SvoToStlSurfaceNetsConversion") != nullptr);
    CHECK(factory.create("LandscapeGenerator") != nullptr);
    CHECK(factory.create("CalculateConnectedComponents") != nullptr);
    CHECK(factory.create("ClusterByNormal") != nullptr);
    CHECK(factory.create("ExtrudeCadFaces") != nullptr);
    CHECK(factory.create("SimplifyMesh") != nullptr);
    CHECK(factory.create("LoadAsset") != nullptr);
    CHECK(factory.create("SaveAsset") != nullptr);
    CHECK(factory.create("Progress") != nullptr);
    CHECK(factory.create("Preferences") != nullptr);
    CHECK(factory.create("TaskNotification") != nullptr);
    CHECK(factory.create("TextNoteEdit") != nullptr);
    CHECK(factory.create("ColorTableEdit") != nullptr);
    CHECK(factory.create("MaterialEdit") != nullptr);
    CHECK(factory.create("BoxRegionEdit") != nullptr);
    CHECK(factory.create("RectRegionEdit") != nullptr);
    CHECK(factory.create("GradientEdit") != nullptr);
    CHECK(factory.create("ColorGradientEdit") != nullptr);
    CHECK(factory.create("SplitCurveEdit") != nullptr);
    CHECK(factory.create("ConstantNumberEdit") != nullptr);
    CHECK(factory.create("RigidBodyEdit") != nullptr);
    CHECK(factory.create("JointEdit") != nullptr);
    CHECK(factory.create("JointLimitEdit") != nullptr);
    CHECK(factory.create("JointMotorEdit") != nullptr);
    CHECK(factory.create("JointBreakEdit") != nullptr);
    CHECK(factory.create("SdfEdit") != nullptr);
    CHECK(factory.create("CurveSdfEdit") != nullptr);
    CHECK(factory.create("SoftBodyEdit") != nullptr);
    CHECK(factory.create("Script") != nullptr);
    CHECK(factory.create("BaseShapeGenerator") != nullptr);
    CHECK(factory.create("FunctionAssetGenerator") != nullptr);
    CHECK(factory.create("Console") != nullptr);
    CHECK(factory.create("Project") != nullptr);
    CHECK(factory.getAllWindows().size() == 48);
}
#endif
