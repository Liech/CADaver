#include "Database/Port/CadaverPorts.h"

#include "Database/Port/TextSourcePort.h"
#include "Database/Port/TextureSourcePort.h"
#include "Database/Port/TextureTargetPort.h"

CadaverPorts::CadaverPorts() {}

CadaverPorts::~CadaverPorts() {}

CADacomb::SceneGraph::PortFactory CadaverPorts::createPortFactory()
{
    CADacomb::SceneGraph::PortFactory factory;
    factory.registerPort("TextureSourcePort", []() { return std::make_unique<TextureSourcePort>(); });
    factory.registerPort("TextureTargetPort", []() { return std::make_unique<TextureTargetPort>(); });
    factory.registerPort("TextSourcePort", []() { return std::make_unique<TextSourcePort>(); });
    return factory;
}

CADacomb::SceneGraph::PortColorRegistry CadaverPorts::createPortColorRegistry()
{
    CADacomb::SceneGraph::PortColorRegistry registry;
    registry.registerColor("Texture", glm::u8vec4(199, 199, 41, 255));
    registry.registerColor("Text", glm::u8vec4(112, 178, 255, 255));
    return registry;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadaverPorts/RegistersPortsAndBlenderTextureColor")
{
    CADacomb::SceneGraph::PortFactory factory = CadaverPorts::createPortFactory();
    CHECK(factory.isRegistered("OriginPort"));
    CHECK(factory.isRegistered("MatrixPort"));
    CHECK(factory.isRegistered("TextureSourcePort"));
    CHECK(factory.isRegistered("TextureTargetPort"));

    CADacomb::SceneGraph::PortColorRegistry registry = CadaverPorts::createPortColorRegistry();
    CHECK(registry.hasColor("Base"));
    CHECK(registry.hasColor("Texture"));
    CHECK(registry.getColor("Texture") == glm::u8vec4(199, 199, 41, 255));
}
#endif
