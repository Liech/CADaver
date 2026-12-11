#include "Windows/ProjectExplorer/Cards/TextNoteAssetCard.h"

#include "Execution/GatedDatabase.h"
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

void TextNoteAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {    "type",      "GetTextNote" },
                             { "version",                  1 },
                             {   "asset", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetTextNote")
    {
        return;
    }

    std::string preview = CardTextFormatter::formatSingleLinePreview(res.value("text", std::string()), 48);
    if (!preview.empty())
    {
        ImGui::TextDisabled("%s", preview.c_str());
    }
}
