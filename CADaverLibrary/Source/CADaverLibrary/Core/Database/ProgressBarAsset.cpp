#include "Core/Database/ProgressBarAsset.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"

#include <chrono>

ProgressBarAsset::ProgressBarAsset() {}

ProgressBarAsset::~ProgressBarAsset() {}

std::string ProgressBarAsset::getType() const
{
    return "Progress";
}

std::string ProgressBarAsset::getDescription() const
{
    return "Asset: Progress\nPurpose: Placeholder for a running asynchronous task. Represents an in-progress asynchronous operation (name and progress) that temporarily replaces the assets consumed by that operation in the project.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ProgressBarAsset::createPorts() const
{
    return {};
}

bool ProgressBarAsset::hasVisualRepresentation() const
{
    return false;
}

const CADacomb::GUID& ProgressBarAsset::getTaskGuid() const
{
    return taskGuid;
}

void ProgressBarAsset::setTaskGuid(const CADacomb::GUID& newTaskGuid)
{
    taskGuid = newTaskGuid;
    markModified();
}

const std::string& ProgressBarAsset::getOperationName() const
{
    return operationName;
}

void ProgressBarAsset::setOperationName(const std::string& newOperationName)
{
    operationName = newOperationName;
    markModified();
}

float ProgressBarAsset::getProgress() const
{
    auto statuses = getProgressTiers();
    if (statuses.empty())
    {
        return 0.0f;
    }
    const auto& status = statuses.back();
    if (status.max == 0)
    {
        return 0.0f;
    }
    return static_cast<float>(status.current) / static_cast<float>(status.max);
}

std::vector<CADacomb::ProgressBarStatus> ProgressBarAsset::getProgressTiers() const
{
    return CADacomb::ProgressBar::getProgress(taskGuid);
}

std::vector<std::shared_ptr<const Asset>> ProgressBarAsset::getAbductedAssets() const
{
    return std::vector<std::shared_ptr<const Asset>>(abductedAssets.begin(), abductedAssets.end());
}

void ProgressBarAsset::setAbductedAssets(const std::vector<std::shared_ptr<Asset>>& newAbductedAssets)
{
    abductedAssets = newAbductedAssets;
    markModified();
}

std::shared_future<Polyglot::Node> ProgressBarAsset::getFuture() const
{
    return future;
}

void ProgressBarAsset::setFuture(const std::shared_future<Polyglot::Node>& newFuture)
{
    future = newFuture;
}

bool ProgressBarAsset::isReady() const
{
    if (!future.valid())
    {
        return false;
    }
    return future.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

Polyglot::Node ProgressBarAsset::getResult() const
{
    if (isReady())
    {
        return future.get();
    }
    return {};
}

void ProgressBarAsset::cancel() const
{
    CADacomb::ProgressBar::cancel(taskGuid);
}

size_t ProgressBarAsset::getSizeInBytes() const
{
    return sizeof(*this);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ProgressBarAsset/ConstructionAndState")
{
    CADacomb::GUID   taskGuid = CADacomb::GUID::random();
    ProgressBarAsset asset;
    asset.setName("Task");
    asset.setTaskGuid(taskGuid);
    asset.setOperationName("Convert");

    CHECK(asset.getName() == "Task");
    CHECK(asset.getTaskGuid() == taskGuid);
    CHECK(asset.getOperationName() == "Convert");
    CHECK(asset.getType() == "Progress");
    CHECK_FALSE(asset.isReady());
}
#endif
