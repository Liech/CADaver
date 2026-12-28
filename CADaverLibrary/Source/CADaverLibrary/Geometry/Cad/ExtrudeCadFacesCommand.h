#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace CADacomb::CAD
{
    class Shape;
}

// Command that extrudes one or more selected B-Rep faces of a CadAsset along their outward normals.
class ExtrudeCadFacesCommand : public Command
{
  public:
    ExtrudeCadFacesCommand();
    virtual ~ExtrudeCadFacesCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID                        assetGuid;
    std::vector<size_t>                   faceIndices;
    double                                distance = 1.0;
    std::shared_ptr<CADacomb::CAD::Shape> previousShape;
    std::shared_ptr<CADacomb::CAD::Shape> extrudedShape;
};
