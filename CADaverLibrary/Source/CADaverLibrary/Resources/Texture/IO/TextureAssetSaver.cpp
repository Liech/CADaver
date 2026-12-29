#include "Resources/Texture/IO/TextureAssetSaver.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Resources/Texture/TextureResource.h"

#include <vector>

TextureAssetSaver::TextureAssetSaver() {}

TextureAssetSaver::~TextureAssetSaver() {}

bool TextureAssetSaver::save(const Asset& asset, const Polyglot::Node& destination) const
{
    CADacomb::ProgressBar bar(2, "Saving PNG texture resource");
    if (bar.isCanceled())
    {
        return false;
    }

    const auto&          textureResource = static_cast<const TextureResource&>(asset);
    std::vector<uint8_t> bytes           = textureResource.getTexture().encodeToPngMemory();
    bar.addProgress(1);

    if (bar.isCanceled())
    {
        return false;
    }

    if (!IOValueGrabber::deliverBytes(destination, bytes))
    {
        return false;
    }

    bar.addProgress(1);
    return true;
}

#ifdef ISTESTPROJECT
#include "Resources/Texture/IO/TextureAssetLoader.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextureAssetSaver/RoundTripPng")
{
    auto tex = std::make_shared<CADacomb::Texture::Texture>(2, 2, glm::u8vec4(10, 20, 30, 255));
    tex->setPixel(1, 1, glm::u8vec4(250, 125, 0, 255));

    TextureResource resource;
    resource.setTexture(tex);

    std::vector<uint8_t> savedBytes;
    Polyglot::Node       destCallback(std::function<Polyglot::Node(const Polyglot::Node&)>(
      [&savedBytes](const Polyglot::Node& data) -> Polyglot::Node
      {
          savedBytes = data.asBinary();
          return Polyglot::Node(true);
      }));

    TextureAssetSaver saver;
    REQUIRE(saver.save(resource, destCallback));
    REQUIRE_FALSE(savedBytes.empty());

    TextureAssetLoader loader;
    auto               loaded = std::dynamic_pointer_cast<TextureResource>(loader.load("TestTex", Polyglot::Node(savedBytes)));
    REQUIRE(loaded != nullptr);
    CHECK(loaded->getTexture().getWidth() == 2);
    CHECK(loaded->getTexture().getHeight() == 2);
    CHECK(loaded->getTexture().getPixel(1, 1) == glm::u8vec4(250, 125, 0, 255));
}
#endif
