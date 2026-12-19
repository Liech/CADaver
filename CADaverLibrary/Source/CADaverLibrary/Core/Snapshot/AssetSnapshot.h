#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "Core/Snapshot/AssetDetailQuery.h"
#include "Core/Snapshot/PortSnapshot.h"
#include "Polyglot/Node.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Asset-agnostic snapshot of a single project asset (identity, lifecycle revision, visibility, selection, and ports).
class AssetSnapshot
{
  public:
    AssetSnapshot();
    virtual ~AssetSnapshot();

    static AssetSnapshot fromNode(const Polyglot::Node& node);
    Polyglot::Node       toNode() const;

    const CADacomb::GUID&            getId() const;
    void                             setId(const CADacomb::GUID& newId);
    const std::string&               getName() const;
    void                             setName(const std::string& newName);
    const std::string&               getType() const;
    void                             setType(const std::string& newType);
    const std::string&               getDescription() const;
    void                             setDescription(const std::string& newDescription);
    size_t                           getRevision() const;
    void                             setRevision(size_t newRevision);
    size_t                           getSizeInBytes() const;
    void                             setSizeInBytes(size_t bytes);
    bool                             isVisible() const;
    void                             setVisible(bool value);
    bool                             isSelected() const;
    void                             setSelected(bool value);
    const std::vector<PortSnapshot>& getPorts() const;
    void                             setPorts(std::vector<PortSnapshot> newPorts);
    void                             addPort(const PortSnapshot& port);

    std::optional<PortSnapshot>        findPort(const CADacomb::GUID& portId) const;
    AssetDetailQuery                   getDetails() const;
    void                               setDetailProvider(std::function<AssetDetailQuery()> provider);
    std::unique_ptr<BulkViewRAII>      getBulkView() const;
    void                               setBulkViewProvider(std::function<std::unique_ptr<BulkViewRAII>()> provider);
    std::unique_ptr<SelectionViewRAII> getSelectionView() const;
    void                               setSelectionViewProvider(std::function<std::unique_ptr<SelectionViewRAII>()> provider);

  private:
    CADacomb::GUID                                    id;
    std::string                                       name;
    std::string                                       type;
    std::string                                       description;
    size_t                                            revision    = 0;
    size_t                                            sizeInBytes = 0;
    bool                                              visible     = true;
    bool                                              selected    = false;
    std::vector<PortSnapshot>                         ports;
    std::function<AssetDetailQuery()>                 detailProvider;
    std::function<std::unique_ptr<BulkViewRAII>()>    bulkViewProvider;
    std::function<std::unique_ptr<SelectionViewRAII>()> selectionViewProvider;
};
