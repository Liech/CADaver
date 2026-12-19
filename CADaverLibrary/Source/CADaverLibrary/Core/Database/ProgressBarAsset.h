#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Asset.h"
#include "Polyglot/Node.h"

#include <future>
#include <memory>
#include <string>
#include <vector>

// Represents an in-progress asynchronous task replacing abducted assets in the project.
class ProgressBarAsset : public Asset
{
  public:
    ProgressBarAsset();
    virtual ~ProgressBarAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    bool                                                     hasVisualRepresentation() const override;

    const CADacomb::GUID& getTaskGuid() const;
    void                  setTaskGuid(const CADacomb::GUID& taskGuid);

    const std::string& getOperationName() const;
    void               setOperationName(const std::string& operationName);

    float                                    getProgress() const;
    std::vector<CADacomb::ProgressBarStatus> getProgressTiers() const;

    std::vector<std::shared_ptr<const Asset>> getAbductedAssets() const;
    void                                      setAbductedAssets(const std::vector<std::shared_ptr<Asset>>& abductedAssets);

    std::shared_future<Polyglot::Node> getFuture() const;
    void                               setFuture(const std::shared_future<Polyglot::Node>& newFuture);
    bool                               isReady() const;
    Polyglot::Node                     getResult() const;

    void cancel() const;

    size_t getSizeInBytes() const override;

  private:
    CADacomb::GUID                      taskGuid;
    std::string                         operationName;
    std::vector<std::shared_ptr<Asset>> abductedAssets;
    std::shared_future<Polyglot::Node>  future;
};
