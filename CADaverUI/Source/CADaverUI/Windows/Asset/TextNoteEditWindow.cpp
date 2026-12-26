#include "Windows/Asset/TextNoteEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <cstring>
#include <imgui.h>
#include <vector>

TextNoteEditWindow::TextNoteEditWindow() {}

TextNoteEditWindow::~TextNoteEditWindow() {}

std::string TextNoteEditWindow::getType() const
{
    return "TextNoteEdit";
}

std::string TextNoteEditWindow::getDescription() const
{
    return "Window: TextNoteEdit\n"
           "Title: Edit Text Note\n"
           "Purpose: Self-sufficient dialog for selecting, creating, authoring, and managing TextNote assets.\n\n"
           "Parameters:\n"
           "  - Note: ComboBox selecting the active TextNote asset in the project\n"
           "  - Title: Input field defining the note asset name\n"
           "  - Body: Multi-line text editor for authoring note content\n\n"
           "Dispatched Commands: CreateTextNote, GetTextNote, UpdateTextNote, RenameAsset, RemoveAsset";
}

void TextNoteEditWindow::setTarget(const CADacomb::GUID& targetNoteGuid)
{
    currentNoteGuid = targetNoteGuid;
    needsSync       = true;
}

void TextNoteEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(500.0f, 440.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Edit Text Note", &openState))
    {
        handleEscapeClose();

        nlohmann::json assetsJson = gatedDatabase
                                      ->execute({
                                        {    "type", "GetAssets" },
                                        { "version",           1 }
        })
                                      .toJson();
        if (assetsJson.at("type").get<std::string>() != "GetAssets")
        {
            ImGui::End();
            return;
        }

        std::vector<nlohmann::json> notes;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "TextNote")
            {
                notes.push_back(asset);
            }
        }

        if (notes.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No text notes in project.");
            ImGui::Spacing();

            if (ImGui::Button("New Note", ImVec2(120.0f, 0.0f)))
            {
                defer->defer(
                  [this]()
                  {
                      nlohmann::json res = gatedDatabase
                                             ->execute({
                                               {    "type", "CreateTextNote" },
                                               { "version",                1 },
                                               {    "name",           "Note" },
                                               {    "text",               "" },
                                               {  "parent",               "" }
                      })
                                             .toJson();
                      if (res.at("type").get<std::string>() == "CreateTextNote")
                      {
                          currentNoteGuid = CADacomb::GUID(res.at("asset").get<std::string>());
                          needsSync       = true;
                      }
                  });
            }

            ImGui::End();
            return;
        }

        int activeNoteIdx = -1;
        for (size_t i = 0; i < notes.size(); i++)
        {
            if (CADacomb::GUID(notes[i].at("assetGuid").get<std::string>()) == currentNoteGuid)
            {
                activeNoteIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeNoteIdx < 0)
        {
            activeNoteIdx   = 0;
            currentNoteGuid = CADacomb::GUID(notes[0].at("assetGuid").get<std::string>());
            needsSync       = true;
        }

        const nlohmann::json& activeNote      = notes[static_cast<size_t>(activeNoteIdx)];
        std::string           activeNoteName  = activeNote.at("name").get<std::string>();
        std::string           previewNoteName = activeNoteName.empty() ? "Untitled Note" : activeNoteName;
        if (ImGui::BeginCombo("Note", previewNoteName.c_str()))
        {
            for (const nlohmann::json& note : notes)
            {
                CADacomb::GUID noteGuid   = CADacomb::GUID(note.at("assetGuid").get<std::string>());
                std::string    noteName   = note.at("name").get<std::string>();
                bool           isSelected = (noteGuid == currentNoteGuid);
                std::string    itemLabel  = (noteName.empty() ? "Untitled Note" : noteName) + "##" + noteGuid.toString();
                if (ImGui::Selectable(itemLabel.c_str(), isSelected))
                {
                    currentNoteGuid = noteGuid;
                    needsSync       = true;
                }
            }
            ImGui::EndCombo();
        }

        if (needsSync)
        {
            nlohmann::json noteRes = gatedDatabase
                                       ->execute({
                                         {    "type",              "GetTextNote" },
                                         { "version",                          1 },
                                         {   "asset", currentNoteGuid.toString() }
            })
                                       .toJson();
            if (noteRes.at("type").get<std::string>() == "GetTextNote")
            {
                cachedName = noteRes.at("name").get<std::string>();
                cachedText = noteRes.at("text").get<std::string>();
            }
            needsSync = false;
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        char nameBuf[128];
        std::strncpy(nameBuf, cachedName.c_str(), sizeof(nameBuf));
        nameBuf[sizeof(nameBuf) - 1] = '\0';
        if (ImGui::InputText("Title", nameBuf, sizeof(nameBuf)))
        {
            cachedName = nameBuf;
        }

        ImGui::Spacing();

        char textBuf[4096];
        std::strncpy(textBuf, cachedText.c_str(), sizeof(textBuf));
        textBuf[sizeof(textBuf) - 1] = '\0';
        if (ImGui::InputTextMultiline("##NoteBody", textBuf, sizeof(textBuf), ImVec2(-1.0f, -40.0f)))
        {
            cachedText = textBuf;
        }

        ImGui::Spacing();

        if (ImGui::Button("Save", ImVec2(90.0f, 0.0f)))
        {
            CADacomb::GUID noteToUpdate = currentNoteGuid;
            std::string    updatedName  = cachedName;
            std::string    updatedText  = cachedText;
            defer->defer(
              [this, noteToUpdate, updatedName, updatedText]()
              {
                  gatedDatabase->execute({
                    {    "type",           "RenameAsset" },
                    { "version",                       1 },
                    {   "asset", noteToUpdate.toString() },
                    {    "name",             updatedName }
                  });
                  gatedDatabase->execute({
                    {    "type",        "UpdateTextNote" },
                    { "version",                       1 },
                    {   "asset", noteToUpdate.toString() },
                    {    "text",             updatedText }
                  });
              });
        }

        ImGui::SameLine();
        if (ImGui::Button("New", ImVec2(90.0f, 0.0f)))
        {
            defer->defer(
              [this]()
              {
                  nlohmann::json res = gatedDatabase
                                         ->execute({
                                           {    "type", "CreateTextNote" },
                                           { "version",                1 },
                                           {    "name",       "New Note" },
                                           {    "text",               "" },
                                           {  "parent",               "" }
                  })
                                         .toJson();
                  if (res.at("type").get<std::string>() == "CreateTextNote")
                  {
                      currentNoteGuid = CADacomb::GUID(res.at("asset").get<std::string>());
                      needsSync       = true;
                  }
              });
        }

        ImGui::SameLine();
        if (ImGui::Button("Delete", ImVec2(100.0f, 0.0f)))
        {
            CADacomb::GUID noteToDelete = currentNoteGuid;
            defer->defer(
              [this, noteToDelete]()
              {
                  gatedDatabase->execute({
                    {      "type",           "RemoveAsset" },
                    {   "version",                       1 },
                    { "assetGuid", noteToDelete.toString() }
                  });
              });
            currentNoteGuid = CADacomb::GUID();
            needsSync       = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(90.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextNoteEditWindow/TypeAndDescription")
{
    TextNoteEditWindow window;
    CHECK(window.getType() == "TextNoteEdit");
    CHECK(window.getDescription().find("Window: TextNoteEdit") != std::string::npos);
    CHECK(window.getDescription().find("CreateTextNote, GetTextNote, UpdateTextNote, RenameAsset, RemoveAsset") != std::string::npos);
}
#endif
