#include "Windows/Generator/Presets/Fractals/MandelbulbFractalPreset.h"

MandelbulbFractalPreset::MandelbulbFractalPreset() {}

MandelbulbFractalPreset::~MandelbulbFractalPreset() {}

std::string MandelbulbFractalPreset::getName() const
{
    return "Mandelbulb Fractal (SDF)";
}

CADacomb::Formula MandelbulbFractalPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdMandelbulb(float3 p)\n"
                "{\n"
                "    float3 z = p;\n"
                "    float dr = 1.0;\n"
                "    float r = 0.0;\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        r = length(z);\n"
                "        if (r > 2.0)\n"
                "        {\n"
                "            return 0.5 * log(r) * r / dr;\n"
                "        }\n"
                "        float theta = acos(clamp(z.z / max(r, 0.0001), -1.0, 1.0));\n"
                "        float phi = atan2(z.y, z.x);\n"
                "        dr = pow(r, 7.0) * 8.0 * dr + 1.0;\n"
                "        float zr = pow(r, 8.0);\n"
                "        theta = theta * 8.0;\n"
                "        phi = phi * 8.0;\n"
                "        z = float3(sin(theta) * cos(phi), sin(phi) * sin(theta), cos(theta)) * zr + p;\n"
                "    }\n"
                "    r = max(length(z), 0.0001);\n"
                "    return 0.5 * log(r) * r / dr;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 1.35;\n"
                    "output[0] = sdMandelbulb(p) / 1.35;");
    return f;
}
