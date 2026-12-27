#include "Windows/ProjectExplorer/Cards/TextNoteAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

TextNoteAssetCard::TextNoteAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

TextNoteAssetCard::~TextNoteAssetCard() {}

void TextNoteAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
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

void TextNoteAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* noteAsset = dynamic_cast<const TextNoteAsset*>(readView.tryGetAsset(getId()));
    if (!noteAsset)
    {
        return;
    }

    std::string preview = CardTextFormatter::formatSingleLinePreview(noteAsset->getText(), 48);
    if (!preview.empty())
    {
        ImGui::TextDisabled("%s", preview.c_str());
    }
}
