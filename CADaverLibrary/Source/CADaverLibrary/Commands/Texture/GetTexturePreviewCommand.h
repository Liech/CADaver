#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <cstdint>

// Command returning a small downsampled RGBA thumbnail for a TextureResource or linked TextureAsset.
class GetTexturePreviewCommand : public Command
{
  public:
    GetTexturePreviewCommand();
    virtual ~GetTexturePreviewCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual nlohmann::json execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
    uint32_t       maxSize = 16;
    CADacomb::GUID knownSourceGuid;
    size_t         knownRevision = 0;
    bool           hasKnownState = false;
};
