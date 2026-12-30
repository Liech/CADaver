#include "Windows/Generator/Presets/Basic/NoisyPlanetPreset.h"

NoisyPlanetPreset::NoisyPlanetPreset() {}

NoisyPlanetPreset::~NoisyPlanetPreset() {}

std::string NoisyPlanetPreset::getName() const
{
    return "Noisy Planet (SDF + FBM)";
}

CADacomb::Formula NoisyPlanetPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper(getNoiseHelper());
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "float r = length(p);\n"
                    "float disp = 0.14 * fbmNoise(p);\n"
                    "output[0] = (r - (0.65 + disp)) * 0.6;");
    return f;
}

std::string NoisyPlanetPreset::getNoiseHelper() const
{
    return "float hash31(float3 p)\n"
           "{\n"
           "    float h = sin(dot(p, float3(127.1, 311.7, 74.7))) * 43758.5453;\n"
           "    return fract(h);\n"
           "}\n"
           "float valueNoise3d(float3 p)\n"
           "{\n"
           "    float3 i = floor(p);\n"
           "    float3 f = fract(p);\n"
           "    float3 u = f * f * (3.0 - 2.0 * f);\n"
           "    float n000 = hash31(i + float3(0.0, 0.0, 0.0));\n"
           "    float n100 = hash31(i + float3(1.0, 0.0, 0.0));\n"
           "    float n010 = hash31(i + float3(0.0, 1.0, 0.0));\n"
           "    float n110 = hash31(i + float3(1.0, 1.0, 0.0));\n"
           "    float n001 = hash31(i + float3(0.0, 0.0, 1.0));\n"
           "    float n101 = hash31(i + float3(1.0, 0.0, 1.0));\n"
           "    float n011 = hash31(i + float3(0.0, 1.0, 1.0));\n"
           "    float n111 = hash31(i + float3(1.0, 1.0, 1.0));\n"
           "    float nx00 = lerp(n000, n100, u.x);\n"
           "    float nx10 = lerp(n010, n110, u.x);\n"
           "    float nx01 = lerp(n001, n101, u.x);\n"
           "    float nx11 = lerp(n011, n111, u.x);\n"
           "    float nxy0 = lerp(nx00, nx10, u.y);\n"
           "    float nxy1 = lerp(nx01, nx11, u.y);\n"
           "    return lerp(nxy0, nxy1, u.z) * 2.0 - 1.0;\n"
           "}\n"
           "float fbmNoise(float3 p)\n"
           "{\n"
           "    float sum = 0.0;\n"
           "    float amp = 0.5;\n"
           "    float freq = 2.5;\n"
           "    for (int o = 0; o < 4; o++)\n"
           "    {\n"
           "        sum = sum + amp * valueNoise3d(p * freq);\n"
           "        freq = freq * 2.0;\n"
           "        amp = amp * 0.5;\n"
           "    }\n"
           "    return sum;\n"
           "}";
}
