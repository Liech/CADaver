#include "Windows/Generator/Presets/Basic/TorusSdfPreset.h"

TorusSdfPreset::TorusSdfPreset() {}

TorusSdfPreset::~TorusSdfPreset() {}

std::string TorusSdfPreset::getName() const
{
    return "Torus (SDF)";
}

CADacomb::Formula TorusSdfPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdTorus(float3 p, float majorR, float minorR)\n"
                "{\n"
                "    float qx = sqrt(p.x * p.x + p.z * p.z) - majorR;\n"
                "    return sqrt(qx * qx + p.y * p.y) - minorR;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "output[0] = sdTorus(p, 0.6, 0.22);");
    return f;
}
