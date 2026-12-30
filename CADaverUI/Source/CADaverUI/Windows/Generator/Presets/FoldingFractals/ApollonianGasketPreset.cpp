#include "Windows/Generator/Presets/FoldingFractals/ApollonianGasketPreset.h"

ApollonianGasketPreset::ApollonianGasketPreset() {}

ApollonianGasketPreset::~ApollonianGasketPreset() {}

std::string ApollonianGasketPreset::getName() const
{
    return "Apollonian Gasket (SDF)";
}

CADacomb::Formula ApollonianGasketPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdApollonian(float3 p)\n"
                "{\n"
                "    float3 z = p;\n"
                "    float scale = 1.0;\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        float zx = fract(z.x * 0.5 + 0.5) * 2.0 - 1.0;\n"
                "        float zy = fract(z.y * 0.5 + 0.5) * 2.0 - 1.0;\n"
                "        float zz = fract(z.z * 0.5 + 0.5) * 2.0 - 1.0;\n"
                "        z = float3(zx, zy, zz);\n"
                "        float r2 = dot(z, z);\n"
                "        float k = 1.28 / max(r2, 0.0001);\n"
                "        z = z * k;\n"
                "        scale = scale * k;\n"
                "    }\n"
                "    return (0.25 * abs(z.y) - 0.015) / max(scale, 0.0001);\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "float bounds = length(p) - 0.85;\n"
                    "float d = sdApollonian(p * 1.45) / 1.45;\n"
                    "output[0] = max(bounds, d);");
    return f;
}
