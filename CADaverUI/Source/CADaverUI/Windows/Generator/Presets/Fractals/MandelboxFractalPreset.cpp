#include "Windows/Generator/Presets/Fractals/MandelboxFractalPreset.h"

MandelboxFractalPreset::MandelboxFractalPreset() {}

MandelboxFractalPreset::~MandelboxFractalPreset() {}

std::string MandelboxFractalPreset::getName() const
{
    return "Mandelbox Fractal (SDF)";
}

CADacomb::Formula MandelboxFractalPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdMandelbox(float3 p)\n"
                "{\n"
                "    float scale = 2.0;\n"
                "    float minRadius2 = 0.25;\n"
                "    float fixedRadius2 = 1.0;\n"
                "    float3 z = p;\n"
                "    float dr = 1.0;\n"
                "    for (int i = 0; i < 10; i++)\n"
                "    {\n"
                "        z = clamp(z, -1.0, 1.0) * 2.0 - z;\n"
                "        float r2 = dot(z, z);\n"
                "        if (r2 < minRadius2)\n"
                "        {\n"
                "            float temp = fixedRadius2 / minRadius2;\n"
                "            z = z * temp;\n"
                "            dr = dr * temp;\n"
                "        }\n"
                "        if (r2 >= minRadius2 && r2 < fixedRadius2)\n"
                "        {\n"
                "            float temp = fixedRadius2 / r2;\n"
                "            z = z * temp;\n"
                "            dr = dr * temp;\n"
                "        }\n"
                "        z = z * scale + p;\n"
                "        dr = dr * abs(scale) + 1.0;\n"
                "    }\n"
                "    return (length(z) - 2.0) / abs(dr);\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 3.2;\n"
                    "output[0] = sdMandelbox(p) / 3.2;");
    return f;
}
