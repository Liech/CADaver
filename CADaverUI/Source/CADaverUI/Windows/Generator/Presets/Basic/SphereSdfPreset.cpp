#include "Windows/Generator/Presets/Basic/SphereSdfPreset.h"

SphereSdfPreset::SphereSdfPreset() {}

SphereSdfPreset::~SphereSdfPreset() {}

std::string SphereSdfPreset::getName() const
{
    return "Sphere (SDF)";
}

CADacomb::Formula SphereSdfPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "output[0] = length(p) - 0.75;");
    return f;
}
