#include "CADaverClient/Workspace/Preferences/CameraPreferences.h"

CameraPreferences::CameraPreferences() {}

CameraPreferences::~CameraPreferences() {}

Polyglot::Node CameraPreferences::toNode() const
{
    Polyglot::Node node = {
        {          "cameraMode",          cameraMode },
        {         "cameraSpeed",         cameraSpeed },
        { "rotationSensitivity", rotationSensitivity },
        {                 "fov",                 fov },
        {           "nearPlane",           nearPlane },
        {            "farPlane",            farPlane },
        {        "orthographic",        orthographic }
    };
    return node;
}

void CameraPreferences::fromNode(const Polyglot::Node& node)
{
    cameraMode          = node["cameraMode"].asInt();
    cameraSpeed         = node["cameraSpeed"].asFloat();
    rotationSensitivity = node["rotationSensitivity"].asDouble();
    fov                 = node["fov"].asFloat();
    nearPlane           = node["nearPlane"].asFloat();
    farPlane            = node["farPlane"].asFloat();
    orthographic        = node["orthographic"].asBool();
    notifyChanged();
}

nlohmann::json CameraPreferences::toJson() const
{
    nlohmann::json jsonObject;
    jsonObject["cameraMode"]          = cameraMode;
    jsonObject["cameraSpeed"]         = cameraSpeed;
    jsonObject["rotationSensitivity"] = rotationSensitivity;
    jsonObject["fov"]                 = fov;
    jsonObject["nearPlane"]           = nearPlane;
    jsonObject["farPlane"]            = farPlane;
    jsonObject["orthographic"]        = orthographic;
    return jsonObject;
}

void CameraPreferences::fromJson(const nlohmann::json& jsonObject)
{
    cameraMode          = jsonObject.at("cameraMode").get<int>();
    cameraSpeed         = jsonObject.at("cameraSpeed").get<float>();
    rotationSensitivity = jsonObject.at("rotationSensitivity").get<double>();
    fov                 = jsonObject.at("fov").get<float>();
    nearPlane           = jsonObject.at("nearPlane").get<float>();
    farPlane            = jsonObject.at("farPlane").get<float>();
    orthographic        = jsonObject.at("orthographic").get<bool>();
    notifyChanged();
}

int CameraPreferences::getCameraMode() const
{
    return cameraMode;
}

void CameraPreferences::setCameraMode(int mode)
{
    cameraMode = mode;
    notifyChanged();
}

float CameraPreferences::getCameraSpeed() const
{
    return cameraSpeed;
}

void CameraPreferences::setCameraSpeed(float speed)
{
    cameraSpeed = speed;
    notifyChanged();
}

double CameraPreferences::getRotationSensitivity() const
{
    return rotationSensitivity;
}

void CameraPreferences::setRotationSensitivity(double sensitivity)
{
    rotationSensitivity = sensitivity;
    notifyChanged();
}

float CameraPreferences::getFov() const
{
    return fov;
}

void CameraPreferences::setFov(float fovVal)
{
    fov = fovVal;
    notifyChanged();
}

float CameraPreferences::getNearPlane() const
{
    return nearPlane;
}

void CameraPreferences::setNearPlane(float nearVal)
{
    nearPlane = nearVal;
    notifyChanged();
}

float CameraPreferences::getFarPlane() const
{
    return farPlane;
}

void CameraPreferences::setFarPlane(float farVal)
{
    farPlane = farVal;
    notifyChanged();
}

bool CameraPreferences::isOrthographic() const
{
    return orthographic;
}

void CameraPreferences::setOrthographic(bool orthographicInput)
{
    orthographic = orthographicInput;
    notifyChanged();
}

bool CameraPreferences::hasModeChangeRequest() const
{
    return modeChangeRequested;
}

int CameraPreferences::getRequestedMode() const
{
    return requestedMode;
}

void CameraPreferences::requestModeChange(int mode)
{
    cameraMode          = mode;
    requestedMode       = mode;
    modeChangeRequested = true;
    notifyChanged();
}

void CameraPreferences::clearModeChangeRequest()
{
    modeChangeRequested = false;
}

size_t CameraPreferences::getRevision() const
{
    return revision;
}

void CameraPreferences::setOnChanged(std::function<void()> callback)
{
    onChanged = std::move(callback);
}

void CameraPreferences::notifyChanged()
{
    revision++;
    if (onChanged)
    {
        onChanged();
    }
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CameraPreferences/Serialization")
{
    CameraPreferences prefs;
    prefs.setCameraMode(1);
    prefs.setCameraSpeed(12.5f);
    prefs.setRotationSensitivity(0.01);
    prefs.setFov(1.2f);
    prefs.setNearPlane(0.1f);
    prefs.setFarPlane(1000.0f);
    prefs.setOrthographic(true);

    nlohmann::json json = prefs.toJson();
    CHECK(json["orthographic"] == true);
    CHECK(json["cameraMode"] == 1);

    CameraPreferences loaded;
    loaded.fromJson(json);
    CHECK(loaded.isOrthographic() == true);
    CHECK(loaded.getCameraMode() == 1);
    CHECK(loaded.getCameraSpeed() == 12.5f);
}
#endif
