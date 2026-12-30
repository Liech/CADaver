#include "Windows/Generator/Presets/Fractals/PseudoKleinianPreset.h"

PseudoKleinianPreset::PseudoKleinianPreset() {}

PseudoKleinianPreset::~PseudoKleinianPreset() {}

std::string PseudoKleinianPreset::getName() const
{
    return "Pseudo-Kleinian Fractal (SDF)";
}

CADacomb::Formula PseudoKleinianPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdPseudoKleinian(float3 p)\n"
                "{\n"
                "    float3 z = p;\n"
                "    float3 csize = float3(0.90, 0.90, 0.90);\n"
                "    float deFactor = 1.0;\n"
                "    for (int i = 0; i < 8; i++)\n"
                "    {\n"
                "        z = clamp(z, -csize, csize) * 2.0 - z;\n"
                "        float r2 = dot(z, z);\n"
                "        float k = max(1.0 / max(r2, 0.0001), 1.0);\n"
                "        z = z * k;\n"
                "        deFactor = deFactor * k;\n"
                "    }\n"
                "    float rxy = sqrt(z.x * z.x + z.y * z.y);\n"
                "    return (max(rxy - 0.92, abs(rxy * z.z) / max(length(z), 0.0001)) - 0.02) / max(deFactor, 0.0001);\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]);\n"
                    "float bounds = length(p) - 0.88;\n"
                    "float d = sdPseudoKleinian(p * 1.45) / 1.45;\n"
                    "output[0] = max(bounds, d);");
    return f;
}
