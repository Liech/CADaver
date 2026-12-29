#pragma once

#include "CADacomb/Scene/Asset/AssetFactory.h"

// Registers all persistent CADaver asset types with CADacomb::Scene::AssetFactory.
class CadaverAssetFactory final
{
  public:
    CadaverAssetFactory();
    virtual ~CadaverAssetFactory();

    static void registerAssets();
};
