#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"

#include "CADacomb/CAD/Curve/SplineSampler.h"
#include "Execution/GatedDatabase.h"
#include "Utility/MatrixJson.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

CurvePortTag::CurvePortTag()
  : BasePortTag("Attaches child assets along the curve by arc-length progress and axial twist.")
{
}

CurvePortTag::~CurvePortTag() {}

void CurvePortTag::computeAttachBinding(GatedDatabase&            gatedDatabase,
                                        const CADacomb::GUID&     parentNodeId,
                                        const CADacomb::GUID&     childNodeId,
                                        const SceneGraphPortItem& parentPort,
                                        std::vector<double>&      outParentParameters,
                                        glm::dmat4&               outLocalOffset) const
{
    outParentParameters = parentPort.getDefaultParameters();
    outLocalOffset      = glm::dmat4(1.0);

    nlohmann::json childTfRes  = gatedDatabase
                                   .execute({
                                     {    "type",         "GetTransform" },
                                     { "version",                      1 },
                                     {    "node", childNodeId.toString() }
    })
                                   .toJson();
    nlohmann::json parentTfRes = gatedDatabase
                                   .execute({
                                     {    "type",          "GetTransform" },
                                     { "version",                       1 },
                                     {    "node", parentNodeId.toString() }
    })
                                   .toJson();

    if (childTfRes.at("type").get<std::string>() != "GetTransform" || parentTfRes.at("type").get<std::string>() != "GetTransform")
    {
        return;
    }

    glm::dmat4 childWorld  = MatrixJson::fromJson(childTfRes.at("transform"));
    glm::dmat4 parentWorld = MatrixJson::fromJson(parentTfRes.at("transform"));

    nlohmann::json portsRes = gatedDatabase
                                .execute({
                                  {    "type",          "GetNodePorts" },
                                  { "version",                       1 },
                                  {    "node", parentNodeId.toString() }
    })
                                .toJson();

    glm::dmat4 portMatrix(1.0);
    if (portsRes.at("type").get<std::string>() == "GetNodePorts")
    {
        std::string targetPortId = parentPort.getPort().toString();
        for (const nlohmann::json& portJson : portsRes.at("ports"))
        {
            if (portJson.at("Id").get<std::string>() == targetPortId && portJson.contains("Sampler"))
            {
                CADacomb::CAD::SplineSampler sampler;
                sampler.fromJson(portJson.at("Sampler"));
                glm::dvec3 childLocalPos = glm::dvec3(glm::inverse(parentWorld) * childWorld[3]);
                double     startProgress = sampler.findClosestProgress(childLocalPos);
                outParentParameters      = { startProgress, 0.0 };
                portMatrix               = sampler.getTransform(startProgress, 0.0);
                break;
            }
        }
    }

    outLocalOffset = glm::inverse(parentWorld * portMatrix) * childWorld;
}

void CurvePortTag::renderTooltipDetails(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    (void)port;
    (void)connectionCount;
    (void)isOutput;
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextDisabled("Parameters");
    ImGui::TableNextColumn();
    ImGui::TextUnformatted("Progress [0..1], Twist (rad)");
}
