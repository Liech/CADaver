#include "Geometry/Sdf/SdfDetailsCollector.h"

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "Core/Database/Database.h"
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

Polyglot::Node SdfDetailsCollector::serializeSdfInputs(const CADacomb::Sdf& sdf)
{
    std::vector<Polyglot::Node> numbersArray;
    numbersArray.reserve(sdf.getNumbers().size());
    for (const auto& [numName, numVal] : sdf.getNumbers())
    {
        numbersArray.push_back(Polyglot::Node({
          {  "name", numName },
          { "value",  numVal }
        }));
    }

    std::vector<Polyglot::Node> gradientsArray;
    gradientsArray.reserve(sdf.getGradients().size());
    for (const auto& [gradName, gradVal] : sdf.getGradients())
    {
        gradientsArray.push_back(Polyglot::Node({
          {     "name",                         gradName },
          { "gradient", Polyglot::Node(gradVal.toJson()) }
        }));
    }

    std::vector<Polyglot::Node> sdfChildrenArray;
    auto                        appendBin = [&](const std::map<std::string, std::pair<std::shared_ptr<CADacomb::Sdf>, glm::dmat4>>& bin, const std::string& opStr)
    {
        for (const auto& [childName, childEntry] : bin)
        {
            if (!childEntry.first)
            {
                continue;
            }
            const CADacomb::Sdf&        childSdf     = *childEntry.first;
            const CADacomb::Formula&    childFormula = childSdf.getFormula();
            const glm::dmat4&           m            = childEntry.second;
            std::vector<Polyglot::Node> matNodes;
            matNodes.reserve(16);
            for (int col = 0; col < 4; col++)
            {
                for (int row = 0; row < 4; row++)
                {
                    matNodes.push_back(Polyglot::Node(m[col][row]));
                }
            }

            Polyglot::Node formulaNode({
              {        "name",                          childFormula.getName() },
              {      "helper",                        childFormula.getHelper() },
              {  "expression",                    childFormula.getExpression() },
              {  "inputCount",  static_cast<int>(childFormula.getInputCount()) },
              { "outputCount", static_cast<int>(childFormula.getOutputCount()) }
            });

            sdfChildrenArray.push_back(Polyglot::Node({
              {            "name",                    childName },
              {         "formula",                  formulaNode },
              { "relInvTransform",                     matNodes },
              {              "op",                        opStr },
              {      "smoothness",     childSdf.getSmoothness() },
              {         "enabled",         childSdf.isEnabled() },
              {        "bindings", serializeSdfInputs(childSdf) }
            }));
        }
    };
    appendBin(sdf.getAddChildren(), "Add");
    appendBin(sdf.getSubtractChildren(), "Subtract");
    appendBin(sdf.getIntersectChildren(), "Intersect");

    Polyglot::Node result({
      {     "numbers",     numbersArray },
      {   "gradients",   gradientsArray },
      { "sdfChildren", sdfChildrenArray }
    });
    if (sdf.hasCurveData())
    {
        result["curveData"] = Polyglot::Node(sdf.getCurveData().toJson());
    }
    return result;
}

void SdfDetailsCollector::populateBindings(const SdfAsset& sdfAsset, const Database& database, Polyglot::Node& target)
{
    CADacomb::Sdf   resolvedSdf    = sdfAsset.resolveSdf(database.getProject(), database.getCurrentTime());
    CADacomb::AABB3 combinedBounds = resolvedSdf.getAABB();
    Polyglot::Node  serialized     = serializeSdfInputs(resolvedSdf);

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

    target["formula"]           = formulaNode;
    target["combinedBoundsMin"] = boundsMin;
    target["combinedBoundsMax"] = boundsMax;
    target["numbers"]           = serialized["numbers"];
    target["gradients"]         = serialized["gradients"];
    target["sdfChildren"]       = serialized["sdfChildren"];
    if (serialized.contains("curveData"))
    {
        target["curveData"] = serialized["curveData"];
    }
}
