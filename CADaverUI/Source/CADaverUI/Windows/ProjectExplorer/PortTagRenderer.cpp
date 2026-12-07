#include "Windows/ProjectExplorer/PortTagRenderer.h"

#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"

#include <imgui.h>
#include <string>

PortTagRenderer::PortTagRenderer() {}

PortTagRenderer::~PortTagRenderer() {}

void PortTagRenderer::render(const SceneGraphViewModel&                                                   model,
                             const SceneGraphNodeItem&                                                    node,
                             float                                                                        startX,
                             float                                                                        maxWidth,
                             SvgIconRenderer&                                                             iconRenderer,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnOutputPort,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnInputPort,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort) const
{
    float lineHeight = ImGui::GetTextLineHeight();
    float spacingX   = lineHeight * 0.25f;
    float currentX   = 0.0f;
    bool  hasAnyPill = false;

    for (const SceneGraphPortItem& port : node.getOutputPorts())
    {
        const PortTag& tag   = tagFactory.getTag(port);
        size_t         count = countOutputConnections(model, node, port);
        if (!tag.shouldDisplay(port, count, true))
        {
            continue;
        }

        float pillWidth = tag.computeWidth(port, count);
        if (!hasAnyPill)
        {
            ImGui::SetCursorPosX(startX);
        }
        else if (currentX + spacingX + pillWidth <= maxWidth)
        {
            ImGui::SameLine(0.0f, spacingX);
            currentX += spacingX;
        }
        else
        {
            ImGui::SetCursorPosX(startX);
            currentX = 0.0f;
        }

        tag.render(model, "##OutPill_" + port.getPort().toString(), count, true, iconRenderer, node, port, onDropOnOutputPort, onClickOutputPort);
        currentX += pillWidth;
        hasAnyPill = true;
    }

    for (const SceneGraphPortItem& port : node.getInputPorts())
    {
        const PortTag& tag   = tagFactory.getTag(port);
        size_t         count = countInputConnections(model, node, port);
        if (!tag.shouldDisplay(port, count, false))
        {
            continue;
        }

        float pillWidth = tag.computeWidth(port, count);
        if (!hasAnyPill)
        {
            ImGui::SetCursorPosX(startX);
        }
        else if (currentX + spacingX + pillWidth <= maxWidth)
        {
            ImGui::SameLine(0.0f, spacingX);
            currentX += spacingX;
        }
        else
        {
            ImGui::SetCursorPosX(startX);
            currentX = 0.0f;
        }

        tag.render(model, "##InPill_" + port.getPort().toString(), count, false, iconRenderer, node, port, onDropOnInputPort, nullptr);
        currentX += pillWidth;
        hasAnyPill = true;
    }
}

const PortTagFactory& PortTagRenderer::getTagFactory() const
{
    return tagFactory;
}

PortTagFactory& PortTagRenderer::getTagFactory()
{
    return tagFactory;
}

size_t PortTagRenderer::countOutputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    size_t count = 0;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == node.getNode() && conn.getParentPort() == port.getPort())
        {
            count++;
        }
    }
    return count;
}

size_t PortTagRenderer::countInputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    size_t count = 0;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getChild() == node.getNode() && conn.getChildPort() == port.getPort())
        {
            count++;
        }
    }
    return count;
}
