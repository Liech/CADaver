#include "Windows/Asset/TextNoteEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/TextNote/TextNoteAsset.h"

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
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(500.0f, 440.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Edit Text Note"))
    {
        handleEscapeClose();

        std::vector<const TextNoteAsset*> notes;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* note = dynamic_cast<const TextNoteAsset*>(readView->tryGetAsset(asset->getId())))
            {
                notes.push_back(note);
            }
        }

        if (notes.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No text notes in project.");
            ImGui::Spacing();

            if (ImGui::Button("New Note", ImVec2(120.0f, 0.0f)))
            {
                deferCommand(
                  {
                    {    "type", "CreateTextNote" },
                    { "version",                1 },
                    {    "name",           "Note" },
                    {    "text",               "" },
                    {  "parent",               "" }
                },
                  [this](const Polyglot::Node& result)
                  {
                      nlohmann::json res = result.toJson();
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
            if (notes[i]->getId() == currentNoteGuid)
            {
                activeNoteIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeNoteIdx < 0)
        {
            activeNoteIdx   = 0;
            currentNoteGuid = notes[0]->getId();
            needsSync       = true;
        }

        const TextNoteAsset* activeNote      = notes[static_cast<size_t>(activeNoteIdx)];
        const std::string&   activeNoteName  = activeNote->getName();
        std::string          previewNoteName = activeNoteName.empty() ? "Untitled Note" : activeNoteName;
        if (ImGui::BeginCombo("Note", previewNoteName.c_str()))
        {
            for (const TextNoteAsset* note : notes)
            {
                const CADacomb::GUID& noteGuid   = note->getId();
                const std::string&    noteName   = note->getName();
                bool                  isSelected = (noteGuid == currentNoteGuid);
                std::string           itemLabel  = (noteName.empty() ? "Untitled Note" : noteName) + "##" + noteGuid.toString();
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
            cachedName = activeNote->getName();
            cachedText = activeNote->getText();
            needsSync  = false;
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
            enqueueCommand({
              {    "type",              "RenameAsset" },
              { "version",                          1 },
              {   "asset", currentNoteGuid.toString() },
              {    "name",                 cachedName }
            });
            enqueueCommand({
              {    "type",           "UpdateTextNote" },
              { "version",                          1 },
              {   "asset", currentNoteGuid.toString() },
              {    "text",                 cachedText }
            });
        }

        ImGui::SameLine();
        if (ImGui::Button("New", ImVec2(90.0f, 0.0f)))
        {
            deferCommand(
              {
                {    "type", "CreateTextNote" },
                { "version",                1 },
                {    "name",       "New Note" },
                {    "text",               "" },
                {  "parent",               "" }
            },
              [this](const Polyglot::Node& result)
              {
                  nlohmann::json res = result.toJson();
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
            enqueueCommand({
              {      "type",              "RemoveAsset" },
              {   "version",                          1 },
              { "assetGuid", currentNoteGuid.toString() }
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
