#pragma once

#include "Core/Execution/Command.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"
#include "Workspace/Selection/Picking/RectSelectionVisibility.h"

#include <glm/glm.hpp>
#include <string>

// Command that selects or deselects assets and sub-objects within a 3D screen-space selection rectangle.
class SelectByRectCommand : public Command
{
  public:
    SelectByRectCommand();
    virtual ~SelectByRectCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    glm::dmat4  viewProjection = glm::dmat4(1.0);
    glm::dvec2  rectMin        = glm::dvec2(-1.0, -1.0);
    glm::dvec2  rectMax        = glm::dvec2(1.0, 1.0);
    std::string mode           = "Replace";
    std::string containment    = "Include";
    std::string visibility     = "XRay";
};
