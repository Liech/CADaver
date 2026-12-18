#pragma once

#include "CADacomb/Scene/Asset/AssetFactory.h"

// Registers all persistent CADaver asset types with CADacomb::Scene::AssetFactory.
class CadaverAssetFactory : public CADacomb::Scene::AssetFactory
{
  public:
    CadaverAssetFactory();
    virtual ~CadaverAssetFactory();
};
