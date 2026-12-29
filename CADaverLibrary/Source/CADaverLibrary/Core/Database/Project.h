#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/Asset/AssetRegistry.h"
#include "Polyglot/Node.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

namespace CADacomb::SceneGraph
{
    class SceneGraph;
}

class Asset;
class TextureResource;

// Headless project model managing assets through CADacomb::Scene::AssetRegistry without rendering dependencies.
class Project final
{
  public:
    Project();
    virtual ~Project();

    void addAsset(std::shared_ptr<Asset> asset);
    void addBorrowedAsset(std::shared_ptr<Asset> asset);
    void removeAsset(const CADacomb::GUID& guid);
    void clear();

    bool                                      setAssetTransformation(const CADacomb::GUID& guid, const glm::dmat4& transformation);
    bool                                      linkResource(const CADacomb::GUID& parentAssetId, const CADacomb::GUID& childAssetId, const std::string& portType);
    std::shared_ptr<const Asset>              getLinkedAsset(const CADacomb::GUID& parentAssetId, const std::string& portType) const;
    std::shared_ptr<Asset>                    getLinkedAsset(const CADacomb::GUID& parentAssetId, const std::string& portType);
    std::vector<std::shared_ptr<const Asset>> getLinkedAssets(const CADacomb::GUID& parentAssetId, const std::string& portType) const;
    bool                                      linkTexture(const CADacomb::GUID& textureResourceId, const CADacomb::GUID& targetAssetId);
    std::shared_ptr<const TextureResource>    getLinkedTexture(const CADacomb::GUID& targetAssetId) const;

    size_t                                    getAssetCount() const;
    bool                                      hasAsset(const CADacomb::GUID& guid) const;
    std::shared_ptr<const Asset>              getAsset(const CADacomb::GUID& guid) const;
    std::shared_ptr<Asset>                    getAsset(const CADacomb::GUID& guid);
    std::vector<std::shared_ptr<const Asset>> getAssets() const;
    std::vector<std::shared_ptr<Asset>>       getAssets();

    CADacomb::Scene::AssetRegistry&                       getAssetRegistry();
    const CADacomb::Scene::AssetRegistry&                 getAssetRegistry() const;
    std::weak_ptr<CADacomb::SceneGraph::SceneGraph>       getSceneGraph();
    std::weak_ptr<const CADacomb::SceneGraph::SceneGraph> getSceneGraph() const;
    const CADacomb::GUID&                                 getRootAssetId() const;
    void                                                  setRootAssetId(const CADacomb::GUID& id);
    void                                                  bindSceneGraphToAssets();

    Polyglot::Node toAPI() const;

  private:
    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> sceneGraph;
    CADacomb::GUID                                    rootAssetId;
};
