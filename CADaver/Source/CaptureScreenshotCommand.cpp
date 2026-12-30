#include "CaptureScreenshotCommand.h"

#include "CADacombRender/TextureImageConverter.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"
#include "Region/Rect/AABB2.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Rendering/Renderer.h"
#include "Resources/Texture/TextureResource.h"

CaptureScreenshotCommand::CaptureScreenshotCommand(Renderer& rendererInput)
  : renderer(rendererInput)
{
}

CaptureScreenshotCommand::~CaptureScreenshotCommand() {}

std::string CaptureScreenshotCommand::getType() const
{
    return "CaptureScreenshot";
}

int CaptureScreenshotCommand::getVersion() const
{
    return 1;
}

std::string CaptureScreenshotCommand::getDescription() const
{
    return "Command: CaptureScreenshot\n"
           "Version: 1\n"
           "Purpose: Captures the current viewport image from the renderer and adds it to the project as a RectRegionAsset with a linked TextureResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CaptureScreenshot\",\n"
           "  \"version\": 1,\n"
           "  \"name\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CaptureScreenshot\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"width\": <int>,\n"
           "  \"height\": <int>\n"
           "}";
}

void CaptureScreenshotCommand::setInput(const Polyglot::Node& node)
{
    assetName = node["name"].asString();
}

void CaptureScreenshotCommand::execute(Database& database)
{
    auto texture = std::make_shared<CADacomb::Texture::Texture>(CADacombRender::TextureImageConverter::fromVulcantImage(renderer.getColor()));

    createdResource = std::make_shared<TextureResource>();
    createdResource->setName(assetName);
    createdResource->setTexture(texture);

    createdRegion = std::make_shared<RectRegionAsset>();
    createdRegion->setName(assetName);
    if (texture->getHeight() > 0)
    {
        double aspect = static_cast<double>(texture->getWidth()) / static_cast<double>(texture->getHeight());
        createdRegion->setBounds(AABB2(glm::dvec2(-aspect * 0.5, -0.5), glm::dvec2(aspect * 0.5, 0.5)));
    }
    createdRegionGuid = createdRegion->getId();

    database.getProject().addAsset(createdRegion);
    database.getProject().addAsset(createdResource);
    database.getProject().linkResource(createdRegion->getId(), createdResource->getId(), "Planar");

    return;
}

bool CaptureScreenshotCommand::isUndoable() const
{
    return createdRegion != nullptr;
}

void CaptureScreenshotCommand::undo(Database& database)
{
    database.getProject().removeAsset(createdRegionGuid);
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
}

void CaptureScreenshotCommand::redo(Database& database)
{
    if (createdRegion && createdResource)
    {
        database.getProject().addAsset(createdRegion);
        database.getProject().addAsset(createdResource);
        database.getProject().linkResource(createdRegion->getId(), createdResource->getId(), "Planar");
    }
}

size_t CaptureScreenshotCommand::getUndoSize() const
{
    size_t size = sizeof(CaptureScreenshotCommand);
    if (createdRegion)
    {
        size += createdRegion->getSizeInBytes();
    }
    if (createdResource)
    {
        size += createdResource->getSizeInBytes();
    }
    return size;
}
