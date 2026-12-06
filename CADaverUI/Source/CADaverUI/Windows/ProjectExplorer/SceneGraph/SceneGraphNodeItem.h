#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"

#include <string>
#include <vector>

// View-model data describing a SceneNode and its associated Asset metadata for ProjectWindow.
class SceneGraphNodeItem
{
  public:
    SceneGraphNodeItem();
    virtual ~SceneGraphNodeItem();

    const CADacomb::GUID&                  getNode() const;
    void                                   setNode(const CADacomb::GUID& node);
    const std::string&                     getName() const;
    void                                   setName(const std::string& name);
    const std::string&                     getAssetType() const;
    void                                   setAssetType(const std::string& assetType);
    bool                                   getIsRoot() const;
    void                                   setIsRoot(bool isRoot);
    bool                                   getVisible() const;
    void                                   setVisible(bool visible);
    bool                                   getHasVisualRepresentation() const;
    void                                   setHasVisualRepresentation(bool hasVisualRepresentation);
    bool                                   getSelected() const;
    void                                   setSelected(bool selected);
    bool                                   getIsFree() const;
    void                                   setIsFree(bool isFree);
    const std::vector<SceneGraphPortItem>& getInputPorts() const;
    std::vector<SceneGraphPortItem>&       getInputPorts();
    const std::vector<SceneGraphPortItem>& getOutputPorts() const;
    std::vector<SceneGraphPortItem>&       getOutputPorts();

  private:
    CADacomb::GUID                  node;
    std::string                     name;
    std::string                     assetType;
    bool                            isRoot                  = false;
    bool                            visible                 = true;
    bool                            hasVisualRepresentation = true;
    bool                            selected                = false;
    bool                            isFree                  = false;
    std::vector<SceneGraphPortItem> inputPorts;
    std::vector<SceneGraphPortItem> outputPorts;
};
