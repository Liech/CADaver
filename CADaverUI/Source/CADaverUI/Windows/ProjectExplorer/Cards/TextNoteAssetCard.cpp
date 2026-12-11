#include "Windows/ProjectExplorer/Cards/TextNoteAssetCard.h"

#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

TextNoteAssetCard::TextNoteAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

TextNoteAssetCard::~TextNoteAssetCard() {}

void TextNoteAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&) const
{
    if (ImGui::MenuItem("Edit Note..."))
    {
        windows.open("TextNoteEdit");
        auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }

    ImGui::Separator();
}

void TextNoteAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("TextNoteEdit");
    auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string TextNoteAssetCard::getIcon() const
{
    return "TextNote";
}
