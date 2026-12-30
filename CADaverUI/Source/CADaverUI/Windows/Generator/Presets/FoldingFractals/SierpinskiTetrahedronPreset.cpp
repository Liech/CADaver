#include "Windows/Generator/Presets/FoldingFractals/SierpinskiTetrahedronPreset.h"

SierpinskiTetrahedronPreset::SierpinskiTetrahedronPreset() {}

SierpinskiTetrahedronPreset::~SierpinskiTetrahedronPreset() {}

std::string SierpinskiTetrahedronPreset::getName() const
{
    return "Sierpinski Tetrahedron (SDF)";
}

CADacomb::Formula SierpinskiTetrahedronPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdSierpinski(float3 p)\n"
                "{\n"
                "    float3 z = p;\n"
                "    float scale = 2.0;\n"
                "    float factor = 1.0;\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        if (z.x + z.y < 0.0)\n"
                "        {\n"
                "            z = float3(-z.y, -z.x, z.z);\n"
                "        }\n"
                "        if (z.x + z.z < 0.0)\n"
                "        {\n"
                "            z = float3(-z.z, z.y, -z.x);\n"
                "        }\n"
                "        if (z.y + z.z < 0.0)\n"
                "        {\n"
                "            z = float3(z.x, -z.z, -z.y);\n"
                "        }\n"
                "        z = z * scale - float3(scale - 1.0, scale - 1.0, scale - 1.0);\n"
                "        factor = factor * scale;\n"
                "    }\n"
                "    return (length(z) - 1.3) / factor;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 1.35;\n"
                    "output[0] = sdSierpinski(p) / 1.35;");
    return f;
}
