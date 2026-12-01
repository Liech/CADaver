#pragma once

#include "CADacomb/Scene/Asset/Asset.h"
#include "CADacomb/Util/GUID.h"
#include "Database/AssetComponent.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Headless base class for project data assets. Must remain decoupled from rendering and graphics APIs.
class Asset : public CADacomb::Scene::Asset
{
  public:
    Asset();
    virtual ~Asset();

    void setName(const std::string& name) override;

    virtual size_t getSizeInBytes() const = 0;

    size_t getRevision() const;

    bool getVisible() const;
    void setVisible(bool visible);

    CADacomb::GUID                               addComponent(std::shared_ptr<AssetComponent> component);
    bool                                         removeComponent(const CADacomb::GUID& componentGuid);
    std::shared_ptr<AssetComponent>              getComponent(const CADacomb::GUID& componentGuid) const;
    std::vector<std::shared_ptr<AssetComponent>> getAttachments() const;

    nlohmann::json toJson(CADacomb::Scene::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore) override;

    template<typename T>
    std::shared_ptr<T> addComponent();

    template<typename T>
    std::vector<std::shared_ptr<T>> getAttachments() const;

    void markModified();

  private:
    std::map<CADacomb::GUID, std::shared_ptr<AssetComponent>> components;
    size_t                                                    revision = 0;
    bool                                                      visible  = true;
};

template<typename T>
std::shared_ptr<T> Asset::addComponent()
{
    auto component = std::make_shared<T>();
    if (!addComponent(component).toString().empty())
    {
        return component;
    }
    return nullptr;
}

template<typename T>
std::vector<std::shared_ptr<T>> Asset::getAttachments() const
{
    std::vector<std::shared_ptr<T>> result;
    for (const auto& pair : components)
    {
        auto typed = std::dynamic_pointer_cast<T>(pair.second);
        if (typed)
        {
            result.push_back(typed);
        }
    }
    return result;
}
