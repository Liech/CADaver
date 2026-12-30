#include "Windows/Generator/Presets/FoldingFractals/KaleidoscopicIcosahedralPreset.h"

KaleidoscopicIcosahedralPreset::KaleidoscopicIcosahedralPreset() {}

KaleidoscopicIcosahedralPreset::~KaleidoscopicIcosahedralPreset() {}

std::string KaleidoscopicIcosahedralPreset::getName() const
{
    return "Kaleidoscopic Icosahedral IFS (SDF)";
}

CADacomb::Formula KaleidoscopicIcosahedralPreset::getFormula() const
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
                "float3 rotZ(float3 p, float a)\n"
                "{\n"
                "    float c = cos(a);\n"
                "    float s = sin(a);\n"
                "    return float3(c * p.x - s * p.y, s * p.x + c * p.y, p.z);\n"
                "}\n"
                "float sdKifsIcosa(float3 p)\n"
                "{\n"
                "    float3 z = p;\n"
                "    float scale = 1.85;\n"
                "    float factor = 1.0;\n"
                "    float3 offset = float3(0.85, 0.55, 0.35);\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        z = abs(z);\n"
                "        if (z.x < z.y)\n"
                "        {\n"
                "            z = float3(z.y, z.x, z.z);\n"
                "        }\n"
                "        if (z.y < z.z)\n"
                "        {\n"
                "            z = float3(z.x, z.z, z.y);\n"
                "        }\n"
                "        if (z.x < z.y)\n"
                "        {\n"
                "            z = float3(z.y, z.x, z.z);\n"
                "        }\n"
                "        z = rotZ(z, 0.42);\n"
                "        z = rotY(z, 0.31);\n"
                "        z = z * scale - offset * (scale - 1.0);\n"
                "        factor = factor * scale;\n"
                "    }\n"
                "    return (length(z) - 1.1) / factor;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 1.45;\n"
                    "output[0] = sdKifsIcosa(p) / 1.45;");
    return f;
}
