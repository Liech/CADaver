#include "Workspace/Selection/SubObjectSelectionFactory.h"

#include "Geometry/Cad/CadEdgeSubObjectSelection.h"
#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include "Geometry/Cad/CadVertexSubObjectSelection.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"
#include "Workspace/Selection/SubObjectSelection.h"

#include <functional>
#include <map>
#include <string>

SubObjectSelectionFactory::SubObjectSelectionFactory() {}

SubObjectSelectionFactory::~SubObjectSelectionFactory() {}

std::shared_ptr<SubObjectSelection> SubObjectSelectionFactory::fromJson(const nlohmann::json& jsonObject)
{
    static const std::map<std::string, std::function<std::shared_ptr<SubObjectSelection>()>> creators = {
        {  "Triangle",  []() { return std::make_shared<TriangleSubObjectSelection>(); } },
        {     "Voxel",     []() { return std::make_shared<VoxelSubObjectSelection>(); } },
        {   "CadFace",   []() { return std::make_shared<CadFaceSubObjectSelection>(); } },
        {   "CadEdge",   []() { return std::make_shared<CadEdgeSubObjectSelection>(); } },
        { "CadVertex", []() { return std::make_shared<CadVertexSubObjectSelection>(); } }
    };

    std::string                         type     = jsonObject.at("type").get<std::string>();
    std::shared_ptr<SubObjectSelection> instance = creators.at(type)();
    instance->fromJson(jsonObject);
    return instance;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SubObjectSelectionFactory/Deserialize")
{
    nlohmann::json triJson = {
        { "Version",          1 },
        {    "type", "Triangle" },
        { "indices",   { 1, 2 } }
    };
    auto tri = SubObjectSelectionFactory::fromJson(triJson);
    REQUIRE(tri != nullptr);
    CHECK(tri->getType() == "Triangle");

    nlohmann::json unknownJson = {
        { "Version",         1 },
        {    "type", "Unknown" }
    };
    CHECK_THROWS(SubObjectSelectionFactory::fromJson(unknownJson));
}

TEST_CASE("SubObjectSelectionFactory/DeserializeCadEdgeAndVertex")
{
    nlohmann::json edgeJson = {
        { "Version",         1 },
        {    "type", "CadEdge" },
        { "edgeIds", { 7, 12 } }
    };
    auto edge = SubObjectSelectionFactory::fromJson(edgeJson);
    REQUIRE(edge != nullptr);
    CHECK(edge->getType() == "CadEdge");
    auto cadEdge = std::dynamic_pointer_cast<CadEdgeSubObjectSelection>(edge);
    REQUIRE(cadEdge != nullptr);
    CHECK(cadEdge->getIds() == std::set<long>{ 7, 12 });

    nlohmann::json vertexJson = {
        {   "Version",           1 },
        {      "type", "CadVertex" },
        { "vertexIds",  { 19, 22 } }
    };
    auto vertex = SubObjectSelectionFactory::fromJson(vertexJson);
    REQUIRE(vertex != nullptr);
    CHECK(vertex->getType() == "CadVertex");
    auto cadVertex = std::dynamic_pointer_cast<CadVertexSubObjectSelection>(vertex);
    REQUIRE(cadVertex != nullptr);
    CHECK(cadVertex->getIds() == std::set<long>{ 19, 22 });
}
#endif
