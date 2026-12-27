#pragma once

#include "Core/Execution/Command.h"

#include <cstddef>
#include <memory>
#include <string>

class CurveSdfAsset;

class CreateCurveSdfCommand : public Command
{
  public:
    CreateCurveSdfCommand();
    virtual ~CreateCurveSdfCommand();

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
    CADacomb::GUID                 assetGuid;
    std::string                    name;
    std::string                    expression;
    std::string                    helper;
    size_t                         samplesPerCurve = 8;
    double                         smoothBlend     = 0.0;
    double                         padding         = 0.5;
    std::shared_ptr<CurveSdfAsset> createdAsset;
};
