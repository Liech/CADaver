#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <cstddef>
#include <string>

class UpdateCurveSdfCommand : public Command
{
  public:
    UpdateCurveSdfCommand();
    virtual ~UpdateCurveSdfCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID assetGuid;
    std::string    expression;
    std::string    helper;
    size_t         samplesPerCurve = 8;
    double         smoothBlend     = 0.0;
    double         padding         = 0.5;
    double         smoothness      = 0.0;

    std::string prevExpression;
    std::string prevHelper;
    size_t      prevSamplesPerCurve = 8;
    double      prevSmoothBlend     = 0.0;
    double      prevPadding         = 0.5;
    double      prevSmoothness      = 0.0;
    bool        executed            = false;
};
