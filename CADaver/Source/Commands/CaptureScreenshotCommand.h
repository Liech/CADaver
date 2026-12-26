#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class Renderer;
class TextureAsset;
class TextureResource;

// Captures the current rendered viewport image and adds it as a TextureAsset to the project.
class CaptureScreenshotCommand : public Command
{
  public:
    CaptureScreenshotCommand(Renderer& renderer);
    virtual ~CaptureScreenshotCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    void           setInput(const Polyglot::Node& node) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    Renderer&                        renderer;
    std::string                      assetName = "Screenshot";
    std::shared_ptr<TextureAsset>    createdAsset;
    std::shared_ptr<TextureResource> createdResource;
    CADacomb::GUID                   createdAssetGuid;
};
