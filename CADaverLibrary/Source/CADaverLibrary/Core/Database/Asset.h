#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/Asset/Asset.h"
#include "Polyglot/Node.h"

#include <string>

// Headless base class for project data assets. Must remain decoupled from rendering and graphics APIs.
class Asset : public CADacomb::Scene::Asset
{
  public:
    Asset();
    virtual ~Asset();

    void setName(const std::string& name) override;

    virtual std::string getDescription() const = 0;
    virtual size_t      getSizeInBytes() const = 0;

    size_t getRevision() const;

    bool         getVisible() const;
    void         setVisible(bool visible);
    virtual bool hasVisualRepresentation() const;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

    virtual Polyglot::Node toData() const;
    virtual Polyglot::Node toAPI() const;

    void markModified();

  private:
    size_t revision = 0;
    bool   visible  = true;
};
