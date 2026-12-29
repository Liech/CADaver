#pragma once

#include "Polyglot/Node.h"

class TextureResource;

// Helper computing a compact 16x16 RGBA thumbnail preview node for TextureAsset and TextureResource detail collectors.
class TexturePreviewHelper final
{
  public:
    static void populate(const TextureResource* textureResource, Polyglot::Node& target);
};
