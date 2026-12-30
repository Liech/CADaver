#include "Windows/Generator/Presets/FoldingFractals/FractalCoralPreset.h"

FractalCoralPreset::FractalCoralPreset() {}

FractalCoralPreset::~FractalCoralPreset() {}

std::string FractalCoralPreset::getName() const
{
    return "Fractal Coral IFS (SDF)";
}

CADacomb::Formula FractalCoralPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float3 rotY(float3 p, float a)\n"
                "{\n"
                "    float c = cos(a);\n"
                "    float s = sin(a);\n"
                "    return float3(c * p.x + s * p.z, p.y, -s * p.x + c * p.z);\n"
                "}\n"
                "float3 rotX(float3 p, float a)\n"
                "{\n"
                "    float c = cos(a);\n"
                "    float s = sin(a);\n"
                "    return float3(p.x, c * p.y - s * p.z, s * p.y + c * p.z);\n"
                "}\n"
                "float sdFractalCoral(float3 p)\n"
                "{\n"
                "    float3 z = p;\n"
                "    float scale = 1.75;\n"
                "    float factor = 1.0;\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        z = float3(abs(z.x), z.y - 0.32, abs(z.z));\n"
                "        z = rotY(z, 0.58);\n"
                "        z = rotX(z, 0.36);\n"
                "        z = z * scale - float3(0.45, 0.35, 0.25);\n"
                "        factor = factor * scale;\n"
                "    }\n"
                "    return (length(z) - 0.95) / factor;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "float bounds = length(p) - 0.88;\n"
                    "float d = sdFractalCoral(p * 1.35) / 1.35;\n"
                    "output[0] = max(bounds, d);");
    return f;
}
