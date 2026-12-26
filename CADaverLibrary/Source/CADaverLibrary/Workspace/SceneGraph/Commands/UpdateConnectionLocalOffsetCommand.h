#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <glm/glm.hpp>

// Updates the localOffset matrix of an existing PortConnection with undo/redo and drag-merge support.
class UpdateConnectionLocalOffsetCommand : public Command
{
  public:
    UpdateConnectionLocalOffsetCommand();
    virtual ~UpdateConnectionLocalOffsetCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    bool           isReadOnly() const override;
    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;
    bool   isMergeable() const override;
    bool   merge(const Command& other) override;

  private:
    CADacomb::GUID connection;
    glm::dmat4     localOffset         = glm::dmat4(1.0);
    glm::dmat4     previousLocalOffset = glm::dmat4(1.0);
    CADacomb::GUID childNode;
};
