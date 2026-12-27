#include "CADaverClient/Execution/ClientCommandRouter.h"

#include "CADaverClient/Workspace/Workspace.h"
#include "Core/Execution/GatedDatabase.h"

#include <unordered_set>

ClientCommandRouter::ClientCommandRouter(GatedDatabase& gatedDatabase, Workspace& workspace)
  : gatedDatabase(gatedDatabase)
  , workspace(workspace)
{
}

ClientCommandRouter::~ClientCommandRouter() {}

bool ClientCommandRouter::isWorkspaceCommand(const std::string& type)
{
    static const std::unordered_set<std::string> workspaceCommands = {
        "SelectAsset",       "SelectByRect",         "PickAsset",         "GetSelection",         "GetCameraPreferences", "UpdateCameraPreferences", "GetRenderPreferences", "UpdateRenderPreferences",
        "GetSVOPreferences", "UpdateSVOPreferences", "GetSdfPreferences", "UpdateSdfPreferences", "GetUIPreferences",     "UpdateUIPreferences"
    };
    return workspaceCommands.count(type) > 0;
}

Polyglot::Node ClientCommandRouter::execute(const Polyglot::Node& command)
{
    Polyglot::Node result = gatedDatabase.execute(command);

    if (command.isMap() && command.contains("type") && command["type"].isString())
    {
        const std::string& type = command["type"].asString();
        if (type == "SelectAsset" || type == "SelectByRect")
        {
            workspace.getSelection().fromJson(gatedDatabase.getSelection().toJson());
        }
        else if (type == "UpdateCameraPreferences" || type == "UpdateRenderPreferences" || type == "UpdateSVOPreferences" || type == "UpdateSdfPreferences" || type == "UpdateUIPreferences")
        {
            workspace.getPreferences().fromJson(gatedDatabase.getPreferences().toJson());
            workspace.markPreferencesDirty();
        }
    }

    return result;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Util/GUID.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ClientCommandRouter/ClassifiesAndRoutesWorkspaceCommands")
{
    CHECK(ClientCommandRouter::isWorkspaceCommand("SelectAsset"));
    CHECK(ClientCommandRouter::isWorkspaceCommand("SelectByRect"));
    CHECK(ClientCommandRouter::isWorkspaceCommand("UpdateCameraPreferences"));
    CHECK(ClientCommandRouter::isWorkspaceCommand("GetUIPreferences"));
    CHECK_FALSE(ClientCommandRouter::isWorkspaceCommand("GenerateCube"));
    CHECK_FALSE(ClientCommandRouter::isWorkspaceCommand("UpdateMaterial"));

    GatedDatabase       gatedDatabase;
    Workspace           workspace;
    ClientCommandRouter router(gatedDatabase, workspace);

    Polyglot::Node cubeRes = router.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                        "RouterCube" }
    });
    REQUIRE(cubeRes["type"].asString() == "GenerateCube");
    std::string cubeGuid = cubeRes["assetGuid"].asString();

    Polyglot::Node selRes = router.execute({
      {       "type", "SelectAsset" },
      {    "version",             1 },
      {  "assetGuid",      cubeGuid },
      {       "mode",     "Replace" },
      { "subObjects",       nullptr }
    });
    REQUIRE(selRes["type"].asString() == "SelectAsset");
    CHECK(workspace.getSelection().isSelected(CADacomb::GUID(cubeGuid)));
    CHECK(workspace.getSelectionRevision() >= 1u);
}
#endif
