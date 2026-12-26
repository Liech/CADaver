#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

namespace CADacomb
{
    class Sdf;
}

// Read-only command resolving all linked Number, Gradient, and attached SDF child inputs for an SdfAsset.
class GetSdfBindingsCommand : public Command
{
  public:
    GetSdfBindingsCommand();
    virtual ~GetSdfBindingsCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    static Polyglot::Node serializeSdfInputs(const CADacomb::Sdf& sdf);

  private:
    CADacomb::GUID assetGuid;
};
