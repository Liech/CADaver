#include "Windows/Generator/Presets/Basic/HollowCubeFramePreset.h"

HollowCubeFramePreset::HollowCubeFramePreset() {}

HollowCubeFramePreset::~HollowCubeFramePreset() {}

std::string HollowCubeFramePreset::getName() const
{
    return "Hollow Cube Frame (CSG)";
}

CADacomb::Formula HollowCubeFramePreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdBox(float3 p, float3 b)\n"
                "{\n"
                "    float3 q = abs(p) - b;\n"
                "    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);\n"
                "}");
    f.setExpression("float x = input[0];\n"
                    "float y = input[1];\n"
                    "float z = input[2];\n"
                    "float boxDist = sdBox(float3(x, y, z), float3(0.72, 0.72, 0.72));\n"
                    "float cylR = 0.48;\n"
                    "float cx = sqrt(y * y + z * z) - cylR;\n"
                    "float cy = sqrt(x * x + z * z) - cylR;\n"
                    "float cz = sqrt(x * x + y * y) - cylR;\n"
                    "float holes = min(cx, min(cy, cz));\n"
                    "output[0] = max(boxDist, -holes);");
    return f;
}
