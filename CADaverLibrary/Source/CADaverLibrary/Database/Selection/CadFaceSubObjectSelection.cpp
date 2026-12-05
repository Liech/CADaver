#include "Database/Selection/CadFaceSubObjectSelection.h"

CadFaceSubObjectSelection::CadFaceSubObjectSelection() {}

CadFaceSubObjectSelection::~CadFaceSubObjectSelection() {}

std::string CadFaceSubObjectSelection::getType() const
{
    return "CadFace";
}

std::shared_ptr<SubObjectSelection> CadFaceSubObjectSelection::clone() const
{
    auto copy         = std::make_shared<CadFaceSubObjectSelection>();
    copy->faceIndices = faceIndices;
    return copy;
}

bool CadFaceSubObjectSelection::isEmpty() const
{
    return faceIndices.empty();
}

void CadFaceSubObjectSelection::merge(const SubObjectSelection& other)
{
    const auto* otherFace = dynamic_cast<const CadFaceSubObjectSelection*>(&other);
    if (!otherFace)
    {
        return;
    }

    for (size_t index : otherFace->faceIndices)
    {
        faceIndices.insert(index);
    }
}

void CadFaceSubObjectSelection::subtract(const SubObjectSelection& other)
{
    const auto* otherFace = dynamic_cast<const CadFaceSubObjectSelection*>(&other);
    if (!otherFace)
    {
        return;
    }

    for (size_t index : otherFace->faceIndices)
    {
        faceIndices.erase(index);
    }
}

nlohmann::json CadFaceSubObjectSelection::toJson() const
{
    nlohmann::json indicesJson = nlohmann::json::array();
    for (size_t index : faceIndices)
    {
        indicesJson.push_back(index);
    }

    nlohmann::json jsonObject;
    jsonObject["Version"] = 1;
    jsonObject["type"]    = getType();
    jsonObject["indices"] = indicesJson;
    return jsonObject;
}

void CadFaceSubObjectSelection::fromJson(const nlohmann::json& jsonObject)
{
    faceIndices.clear();
    int version = jsonObject.at("Version").get<int>();
    if (version == 1)
    {
        for (const auto& item : jsonObject.at("indices"))
        {
            faceIndices.insert(item.get<size_t>());
        }
    }
}

void CadFaceSubObjectSelection::add(size_t index)
{
    faceIndices.insert(index);
}

void CadFaceSubObjectSelection::remove(size_t index)
{
    faceIndices.erase(index);
}

void CadFaceSubObjectSelection::clear()
{
    faceIndices.clear();
}

bool CadFaceSubObjectSelection::contains(size_t index) const
{
    return faceIndices.find(index) != faceIndices.end();
}

std::set<size_t> CadFaceSubObjectSelection::getIndices() const
{
    return std::set<size_t>(faceIndices.begin(), faceIndices.end());
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadFaceSubObjectSelection/JsonMergeSubtractRoundTrip")
{
    CadFaceSubObjectSelection original;
    CHECK(original.isEmpty());
    original.add(1);
    original.add(4);
    original.add(1);

    CHECK(original.getType() == "CadFace");
    CHECK_FALSE(original.isEmpty());
    CHECK(original.getIndices() == std::set<size_t>{ 1, 4 });

    nlohmann::json            serialized = original.toJson();
    CadFaceSubObjectSelection restored;
    restored.fromJson(serialized);
    CHECK(restored.getIndices() == std::set<size_t>{ 1, 4 });

    CadFaceSubObjectSelection extra;
    extra.add(4);
    extra.add(7);
    restored.merge(extra);
    CHECK(restored.getIndices() == std::set<size_t>{ 1, 4, 7 });

    restored.subtract(original);
    CHECK(restored.getIndices() == std::set<size_t>{ 7 });

    restored.clear();
    CHECK(restored.isEmpty());
}
#endif
