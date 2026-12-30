#include "Windows/Generator/Presets/Fractals/AmazingSurfacePreset.h"

AmazingSurfacePreset::AmazingSurfacePreset() {}

AmazingSurfacePreset::~AmazingSurfacePreset() {}

std::string AmazingSurfacePreset::getName() const
{
    return "Amazing Surface Fractal (SDF)";
}

CADacomb::Formula AmazingSurfacePreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdAmazingSurface(float3 p)\n"
                "{\n"
                "    float scale = 1.85;\n"
                "    float minR2 = 0.2;\n"
                "    float fixedR2 = 1.0;\n"
                "    float3 z = p;\n"
                "    float dr = 1.0;\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        float zx = clamp(z.x, -1.0, 1.0) * 2.0 - z.x;\n"
                "        float zz = clamp(z.z, -1.0, 1.0) * 2.0 - z.z;\n"
                "        z = float3(zx, z.y, zz);\n"
                "        float r2 = dot(z, z);\n"
                "        if (r2 < minR2)\n"
                "        {\n"
                "            float k = fixedR2 / minR2;\n"
                "            z = z * k;\n"
                "            dr = dr * k;\n"
                "        }\n"
                "        if (r2 >= minR2 && r2 < fixedR2)\n"
                "        {\n"
                "            float k = fixedR2 / r2;\n"
                "            z = z * k;\n"
                "            dr = dr * k;\n"
                "        }\n"
                "        z = z * scale + p;\n"
                "        dr = dr * abs(scale) + 1.0;\n"
                "    }\n"
                "    return (length(z) - 1.5) / abs(dr);\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "float bounds = length(p) - 0.88;\n"
                    "float d = sdAmazingSurface(p * 2.4) / 2.4;\n"
                    "output[0] = max(bounds, d);");
    return f;
}
