#pragma once

#include "Polyglot/Node.h"

#include <cstddef>
#include <functional>
#include <nlohmann/json.hpp>

// Holds settings for GPU SVO raycasting.
class SVOPreferences final
{
  public:
    SVOPreferences();
    virtual ~SVOPreferences();

    Polyglot::Node toNode() const;
    void           fromNode(const Polyglot::Node& node);

    nlohmann::json toJson() const;
    void           fromJson(const nlohmann::json& jsonObject);

    int  getRenderMode() const;
    void setRenderMode(int mode);

    double getMinPixelSize() const;
    void   setMinPixelSize(double size);

    int  getMaxDepth() const;
    void setMaxDepth(int depth);

    bool   isRebuildRequested() const;
    void   requestRebuild();
    void   clearRebuildRequested();
    size_t getRebuildCounter() const;

    bool isDirty() const;
    void markClean();
    void markDirty();

    size_t getRevision() const;
    void   setOnChanged(std::function<void()> callback);

  private:
    void notifyChanged();

    double                minPixelSize     = 1.0;
    int                   renderMode       = 0;
    int                   maxDepth         = -1;
    bool                  rebuildRequested = false;
    size_t                rebuildCounter   = 0;
    bool                  dirty            = true;
    size_t                revision         = 0;
    std::function<void()> onChanged;
};
