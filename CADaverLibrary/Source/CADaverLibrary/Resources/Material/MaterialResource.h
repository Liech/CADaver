#pragma once

#include "Core/Database/Asset.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <string>

// Headless resource storing a visual RGB color and an 8-bit table index for renderable assets and baking.
class MaterialResource final : public Asset
{
  public:
    MaterialResource();
    virtual ~MaterialResource();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    const glm::vec3& getColor() const;
    void             setColor(const glm::vec3& newColor);

    uint8_t getIndex() const;
    void    setIndex(uint8_t newIndex);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    glm::vec3 color = glm::vec3(0.75f, 0.78f, 0.82f);
    uint8_t   index = 1u;
};
