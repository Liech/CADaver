#pragma once

#include "Core/Database/Asset.h"

#include <memory>
#include <string>
#include <vector>

// Headless text note asset with Base attachment ports (Origin/Children) and a Text Link port.
class TextNoteAsset : public Asset
{
  public:
    TextNoteAsset();
    explicit TextNoteAsset(const std::string& text);
    virtual ~TextNoteAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;

    const std::string& getText() const;
    void               setText(const std::string& text);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    std::string text;
};
