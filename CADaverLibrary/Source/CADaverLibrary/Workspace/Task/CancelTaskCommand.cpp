#include "Workspace/Task/CancelTaskCommand.h"

#include "Core/Database/Database.h"
#include "Core/Database/ProgressBarAsset.h"

CancelTaskCommand::CancelTaskCommand() {}

CancelTaskCommand::~CancelTaskCommand() {}

std::string CancelTaskCommand::getType() const
{
    return "CancelTask";
}

int CancelTaskCommand::getVersion() const
{
    return 1;
}

std::string CancelTaskCommand::getDescription() const
{
    return "Command: CancelTask\n"
           "Version: 1\n"
           "Purpose: Requests cancellation of an in-progress background task.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CancelTask\",\n"
           "  \"version\": 1,\n"
           "  \"taskGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CancelTask\",\n"
           "  \"version\": 1,\n"
           "  \"taskGuid\": <string>\n"
           "}";
}

bool CancelTaskCommand::isReadOnly() const
{
    return false;
}

void CancelTaskCommand::setInput(const Polyglot::Node& node)
{
    taskGuid = CADacomb::GUID(node["taskGuid"].asString());
}

Polyglot::Node CancelTaskCommand::execute(Database& database)
{
    std::shared_ptr<ProgressBarAsset> foundTask = nullptr;
    const auto&                       assets    = database.getProject().getAssets();

    for (const auto& asset : assets)
    {
        auto progressAsset = std::dynamic_pointer_cast<ProgressBarAsset>(asset);
        if (progressAsset && progressAsset->getTaskGuid() == taskGuid)
        {
            foundTask = progressAsset;
            break;
        }
    }

    if (!foundTask)
    {
        return createErrorResponse("TaskNotFound", "Task not found");
    }

    foundTask->cancel();

    return createResponse({
      { "taskGuid", foundTask->getTaskGuid().toString() }
    });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CancelTaskCommand/NotFound")
{
    Database          database;
    CancelTaskCommand cmd;
    cmd.setInput({
      {     "type",                        "CancelTask" },
      {  "version",                                   1 },
      { "taskGuid", CADacomb::GUID::random().toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "Error");
    CHECK(result.at("command") == "CancelTask");
    CHECK(result.at("errorType") == "TaskNotFound");
}

TEST_CASE("CancelTaskCommand/CancelSuccess")
{
    Database       database;
    CADacomb::GUID testTaskGuid = CADacomb::GUID::random();
    auto           task         = std::make_shared<ProgressBarAsset>();
    task->setOperationName("ConvertCadToSvo");
    task->setTaskGuid(testTaskGuid);
    database.getProject().addAsset(task);

    CancelTaskCommand cmd;
    cmd.setInput({
      {     "type",            "CancelTask" },
      {  "version",                       1 },
      { "taskGuid", testTaskGuid.toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "CancelTask");
    CHECK(result.at("taskGuid") == testTaskGuid.toString());
}
#endif
