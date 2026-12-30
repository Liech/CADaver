#include "Windows/Generator/Presets/FoldingFractals/MengerSpongePreset.h"

MengerSpongePreset::MengerSpongePreset() {}

MengerSpongePreset::~MengerSpongePreset() {}

std::string MengerSpongePreset::getName() const
{
    return "Menger Sponge (SDF)";
}

CADacomb::Formula MengerSpongePreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdBox(float3 p, float3 b)\n"
                "{\n"
                "    float3 q = abs(p) - b;\n"
                "    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);\n"
                "}\n"
                "float sdMenger(float3 p)\n"
                "{\n"
                "    float d = sdBox(p, float3(1.0, 1.0, 1.0));\n"
                "    float s = 1.0;\n"
                "    for (int m = 0; m < 4; m++)\n"
                "    {\n"
                "        float3 t = p * s;\n"
                "        float ax = abs(fract(t.x * 0.5) * 2.0 - 1.0);\n"
                "        float ay = abs(fract(t.y * 0.5) * 2.0 - 1.0);\n"
                "        float az = abs(fract(t.z * 0.5) * 2.0 - 1.0);\n"
                "        s = s * 3.0;\n"
                "        float3 r = abs(float3(1.0 - 3.0 * ax, 1.0 - 3.0 * ay, 1.0 - 3.0 * az));\n"
                "        float da = max(r.x, r.y);\n"
                "        float db = max(r.y, r.z);\n"
                "        float dc = max(r.z, r.x);\n"
                "        float c = (min(da, min(db, dc)) - 1.0) / s;\n"
                "        d = max(d, c);\n"
                "    }\n"
                "    return d;\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 1.18;\n"
                    "output[0] = sdMenger(p) / 1.18;");
    return f;
}
