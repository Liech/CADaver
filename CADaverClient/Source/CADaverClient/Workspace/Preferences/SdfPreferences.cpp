#include "CADaverClient/Workspace/Preferences/SdfPreferences.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

SdfPreferences::SdfPreferences() {}

SdfPreferences::~SdfPreferences() {}

Polyglot::Node SdfPreferences::toNode() const
{
    return Polyglot::Node(toJson());
}

void SdfPreferences::fromNode(const Polyglot::Node& node)
{
    fromJson(node.toJson());
}

nlohmann::json SdfPreferences::toJson() const
{
    nlohmann::json jsonObject;
    jsonObject["Version"]         = 1;
    jsonObject["maxSteps"]        = maxSteps;
    jsonObject["hitEpsilon"]      = hitEpsilon;
    jsonObject["stepScale"]       = stepScale;
    jsonObject["normalEpsilon"]   = normalEpsilon;
    jsonObject["ambientStrength"] = ambientStrength;
    return jsonObject;
}

void SdfPreferences::fromJson(const nlohmann::json& jsonObject)
{
    assert(jsonObject.at("Version").get<int>() == 1);

    maxSteps        = jsonObject.at("maxSteps").get<int>();
    hitEpsilon      = jsonObject.at("hitEpsilon").get<double>();
    stepScale       = jsonObject.at("stepScale").get<double>();
    normalEpsilon   = jsonObject.at("normalEpsilon").get<double>();
    ambientStrength = jsonObject.at("ambientStrength").get<double>();
    notifyChanged();
}

int SdfPreferences::getMaxSteps() const
{
    return maxSteps;
}

void SdfPreferences::setMaxSteps(int steps)
{
    maxSteps = steps;
    notifyChanged();
}

double SdfPreferences::getHitEpsilon() const
{
    return hitEpsilon;
}

void SdfPreferences::setHitEpsilon(double epsilon)
{
    hitEpsilon = epsilon;
    notifyChanged();
}

double SdfPreferences::getStepScale() const
{
    return stepScale;
}

void SdfPreferences::setStepScale(double scale)
{
    stepScale = scale;
    notifyChanged();
}

double SdfPreferences::getNormalEpsilon() const
{
    return normalEpsilon;
}

void SdfPreferences::setNormalEpsilon(double epsilon)
{
    normalEpsilon = epsilon;
    notifyChanged();
}

double SdfPreferences::getAmbientStrength() const
{
    return ambientStrength;
}

void SdfPreferences::setAmbientStrength(double strength)
{
    ambientStrength = strength;
    notifyChanged();
}

size_t SdfPreferences::getRevision() const
{
    return revision;
}

void SdfPreferences::setOnChanged(std::function<void()> callback)
{
    onChanged = std::move(callback);
}

void SdfPreferences::notifyChanged()
{
    revision++;
    if (onChanged)
    {
        onChanged();
    }
}

#ifdef ISTESTPROJECT
#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SdfPreferences/JsonRoundTrip")
{
    SdfPreferences prefs;
    prefs.setMaxSteps(256);
    prefs.setHitEpsilon(0.0002);
    prefs.setStepScale(0.75);
    prefs.setNormalEpsilon(0.002);
    prefs.setAmbientStrength(0.4);

    nlohmann::json json = prefs.toJson();
    SdfPreferences loaded;
    loaded.fromJson(json);

    CHECK(loaded.getMaxSteps() == 256);
    CHECK(loaded.getHitEpsilon() == Catch::Approx(0.0002));
    CHECK(loaded.getStepScale() == Catch::Approx(0.75));
    CHECK(loaded.getNormalEpsilon() == Catch::Approx(0.002));
    CHECK(loaded.getAmbientStrength() == Catch::Approx(0.4));
}
#endif
