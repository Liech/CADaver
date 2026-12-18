#include "Snapshot/Details/Resource/TriangulationSkinningDetailsCollector.h"

#include "Database/Asset/Resource/TriangulationSkinningResource.h"

TriangulationSkinningDetailsCollector::TriangulationSkinningDetailsCollector() {}

TriangulationSkinningDetailsCollector::~TriangulationSkinningDetailsCollector() {}

void TriangulationSkinningDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&                                       skinResource = static_cast<const TriangulationSkinningResource&>(asset);
    const CADacomb::Animation::TriangulationSkinning& skinning     = skinResource.getSkinning();
    size_t                                            maxBone      = 0;
    bool                                              hasBone      = false;
    for (const CADacomb::Animation::VertexSkinWeights& vw : skinning.getAllVertexWeights())
    {
        const glm::uvec4& indices = vw.getJointIndices();
        const glm::dvec4& weights = vw.getWeights();
        for (int k = 0; k < 4; ++k)
        {
            if (weights[k] > 0.0)
            {
                if (!hasBone || indices[k] > maxBone)
                {
                    maxBone = indices[k];
                    hasBone = true;
                }
            }
        }
    }
    target["vertexCount"] = skinning.getVertexCount();
    target["boneCount"]   = hasBone ? (maxBone + 1) : 0;
}
