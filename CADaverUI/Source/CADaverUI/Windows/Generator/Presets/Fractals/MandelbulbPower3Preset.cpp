#include "Windows/Generator/Presets/Fractals/MandelbulbPower3Preset.h"

MandelbulbPower3Preset::MandelbulbPower3Preset() {}

MandelbulbPower3Preset::~MandelbulbPower3Preset() {}

std::string MandelbulbPower3Preset::getName() const
{
    return "Mandelbulb Power 3 (SDF)";
}

CADacomb::Formula MandelbulbPower3Preset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdMandelbulbP3(float3 p)\n"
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
                "        dr = pow(r, 2.0) * 3.0 * dr + 1.0;\n"
                "        float zr = pow(r, 3.0);\n"
                "        theta = theta * 3.0;\n"
                "        phi = phi * 3.0;\n"
                "        z = float3(sin(theta) * cos(phi), sin(phi) * sin(theta), cos(theta)) * zr + p;\n"
                "    }\n"
                "    r = max(length(z), 0.0001);\n"
                "    return 0.5 * log(r) * r / dr;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 1.45;\n"
                    "output[0] = sdMandelbulbP3(p) / 1.45;");
    return f;
}
