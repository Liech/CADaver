#pragma once

// Spatial classification of a bounding volume against a selection frustum.
enum class FrustumContainment
{
    Outside,
    Intersecting,
    Inside
};
