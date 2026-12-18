#include "Snapshot/Details/General/TextNoteDetailsCollector.h"

#include "Database/Asset/TextNoteAsset.h"

TextNoteDetailsCollector::TextNoteDetailsCollector() {}

TextNoteDetailsCollector::~TextNoteDetailsCollector() {}

void TextNoteDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& textNote = static_cast<const TextNoteAsset&>(asset);
    target["text"]       = textNote.getText();
}
