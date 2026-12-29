#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Math/Interpolation/Color.h"
#include "Windows/Window.h"

#include <cstddef>
#include <limits>
#include <string>
#include <vector>

// Window for creating, inspecting, and editing ColorTableResource palettes.
class ColorTableEditWindow final : public Window
{
  public:
    ColorTableEditWindow();
    virtual ~ColorTableEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetTableGuid);

  private:
    void syncFromDatabase();
    void commitColors();
    void createDefaultPalette();

    CADacomb::GUID                              currentTableGuid;
    std::vector<CADacomb::Interpolation::Color> cachedColors;
    std::string                                 cachedName;
    size_t                                      cachedRevision       = std::numeric_limits<size_t>::max();
    int                                         selectedIndex        = 1;
    int                                         gradientStartIdx     = 1;
    int                                         gradientEndIdx       = 15;
    int                                         gradientSpaceIdx     = 0;
    float                                       gradientStartSrgb[4] = { 0.15f, 0.25f, 0.55f, 1.0f };
    float                                       gradientEndSrgb[4]   = { 0.95f, 0.75f, 0.25f, 1.0f };
    bool                                        autoApply            = true;
    bool                                        hasUnsavedChanges    = false;
    bool                                        needsSync            = true;
};
