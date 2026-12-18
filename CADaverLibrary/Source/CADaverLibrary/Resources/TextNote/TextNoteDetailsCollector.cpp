#include "Resources/TextNote/TextNoteDetailsCollector.h"

#include "Resources/TextNote/TextNoteAsset.h"

TextNoteDetailsCollector::TextNoteDetailsCollector() {}

TextNoteDetailsCollector::~TextNoteDetailsCollector() {}

void TextNoteDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& textNote = static_cast<const TextNoteAsset&>(asset);
    target["text"]       = textNote.getText();
}
