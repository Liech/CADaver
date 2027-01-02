#pragma once

#include "Workspace/Selection/SubObjectSelection.h"

#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <unordered_set>

// Subobject selection storing selected B-Rep vertex IDs for CAD assets.
class CadVertexSubObjectSelection final : public SubObjectSelection
{
  public:
    CadVertexSubObjectSelection();
    virtual ~CadVertexSubObjectSelection();

    virtual std::string                         getType() const override;
    virtual std::shared_ptr<SubObjectSelection> clone() const override;
    virtual bool                                isEmpty() const override;
    virtual void                                merge(const SubObjectSelection& other) override;
    virtual void                                subtract(const SubObjectSelection& other) override;

    virtual nlohmann::json toJson() const override;
    virtual void           fromJson(const nlohmann::json& jsonObject) override;

    void           add(long id);
    void           remove(long id);
    void           clear();
    bool           contains(long id) const;
    std::set<long> getIds() const;

  private:
    std::unordered_set<long> vertexIds;
};
