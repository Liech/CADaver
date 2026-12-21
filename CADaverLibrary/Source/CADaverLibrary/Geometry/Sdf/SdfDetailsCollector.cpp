#include "Geometry/Sdf/SdfDetailsCollector.h"

#include "Core/Database/Database.h"
#include "Geometry/Sdf/Commands/GetSdfBindingsCommand.h"
#include "Geometry/Sdf/SdfAsset.h"

#include <vector>

SdfDetailsCollector::SdfDetailsCollector() {}

SdfDetailsCollector::~SdfDetailsCollector() {}

void SdfDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& sdfAsset = static_cast<const SdfAsset&>(asset);
    target["expression"] = sdfAsset.getSdf().getFormula().getExpression();
}

void SdfDetailsCollector::populate(const Asset& asset, const Database& database, Polyglot::Node& target) const
{
    const auto& sdfAsset = static_cast<const SdfAsset&>(asset);
    populate(asset, database.getProject(), target);
    populateBindings(sdfAsset, database, target);
}

void SdfDetailsCollector::populateBindings(const SdfAsset& sdfAsset, const Database& database, Polyglot::Node& target)
{
    CADacomb::Sdf   resolvedSdf     = sdfAsset.resolveSdf(database.getProject(), database.getCurrentTime());
    CADacomb::AABB3 combinedBounds  = resolvedSdf.getAABB();
    bool            isAttachedChild = sdfAsset.isAttachedSdfChild(database.getProject());
    Polyglot::Node  serialized      = GetSdfBindingsCommand::serializeSdfInputs(resolvedSdf);

    std::vector<Polyglot::Node> boundsMin = { Polyglot::Node(combinedBounds.getMin().x), Polyglot::Node(combinedBounds.getMin().y), Polyglot::Node(combinedBounds.getMin().z) };
    std::vector<Polyglot::Node> boundsMax = { Polyglot::Node(combinedBounds.getMax().x), Polyglot::Node(combinedBounds.getMax().y), Polyglot::Node(combinedBounds.getMax().z) };

    const CADacomb::Formula& resolvedFormula = resolvedSdf.getFormula();
    Polyglot::Node           formulaNode({
      {        "name",                          resolvedFormula.getName() },
      {      "helper",                        resolvedFormula.getHelper() },
      {  "expression",                    resolvedFormula.getExpression() },
      {  "inputCount",  static_cast<int>(resolvedFormula.getInputCount()) },
      { "outputCount", static_cast<int>(resolvedFormula.getOutputCount()) }
    });

    target["isAttachedSdfChild"] = isAttachedChild;
    target["formula"]            = formulaNode;
    target["combinedBoundsMin"]  = boundsMin;
    target["combinedBoundsMax"]  = boundsMax;
    target["numbers"]            = serialized["numbers"];
    target["gradients"]          = serialized["gradients"];
    target["sdfChildren"]        = serialized["sdfChildren"];
    if (serialized.contains("curveData"))
    {
        target["curveData"] = serialized["curveData"];
    }
}
