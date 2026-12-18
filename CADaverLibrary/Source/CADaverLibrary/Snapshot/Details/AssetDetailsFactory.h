#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

// Pure factory creating concrete AssetDetailsCollector instances by asset type.
class AssetDetailsFactory
{
  public:
    AssetDetailsFactory();
    virtual ~AssetDetailsFactory();

    static AssetDetailsFactory& getInstance();

    void                                   registerCollector(const std::string& assetType, std::function<std::unique_ptr<AssetDetailsCollector>()> creator);
    std::unique_ptr<AssetDetailsCollector> create(const std::string& assetType) const;

  private:
    void registerBuiltins();

    std::unordered_map<std::string, std::function<std::unique_ptr<AssetDetailsCollector>()>> creators;
};
