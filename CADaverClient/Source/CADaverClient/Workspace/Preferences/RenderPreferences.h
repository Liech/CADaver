#pragma once

#include "Polyglot/Node.h"

#include <cstddef>
#include <functional>
#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <string>

// Headless data model managing mesh color, wireframe styling, and face culling preferences.
class RenderPreferences final
{
  public:
    RenderPreferences();
    virtual ~RenderPreferences();

    Polyglot::Node toNode() const;
    void           fromNode(const Polyglot::Node& node);

    nlohmann::json toJson() const;
    void           fromJson(const nlohmann::json& jsonObject);

    const glm::vec3& getMeshColor() const;
    void             setMeshColor(const glm::vec3& color);

    int  getWireframeMode() const;
    void setWireframeMode(int mode);

    const glm::vec3& getWireframeColor() const;
    void             setWireframeColor(const glm::vec3& color);

    int  getCullMode() const;
    void setCullMode(int mode);

    const glm::vec3& getSelectionOutlineColor() const;
    void             setSelectionOutlineColor(const glm::vec3& color);

    size_t getRevision() const;
    void   setOnChanged(std::function<void()> callback);

  private:
    void notifyChanged();

    glm::vec3             meshColor             = glm::vec3(0.7f, 0.75f, 0.85f);
    glm::vec3             wireframeColor        = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3             selectionOutlineColor = glm::vec3(0.62f, 0.65f, 0.70f);
    int                   wireframeMode         = 0;
    int                   cullMode              = 0;
    size_t                revision              = 0;
    std::function<void()> onChanged;
};
