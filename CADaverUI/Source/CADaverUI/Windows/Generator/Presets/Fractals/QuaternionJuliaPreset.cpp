#include "Windows/Generator/Presets/Fractals/QuaternionJuliaPreset.h"

QuaternionJuliaPreset::QuaternionJuliaPreset() {}

QuaternionJuliaPreset::~QuaternionJuliaPreset() {}

std::string QuaternionJuliaPreset::getName() const
{
    return "Quaternion Julia Set (SDF)";
}

CADacomb::Formula QuaternionJuliaPreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdQuaternionJulia(float3 p)\n"
                "{\n"
                "    float4 z = float4(p.x, p.y, p.z, 0.0);\n"
                "    float4 c = float4(-0.2, 0.6, 0.2, 0.2);\n"
                "    float dr = 1.0;\n"
                "    float r = 0.0;\n"
                "    for (int i = 0; i < 10; i++)\n"
                "    {\n"
                "        r = length(z);\n"
                "        if (r > 4.0)\n"
                "        {\n"
                "            return 0.5 * log(r) * r / max(dr, 0.0001);\n"
                "        }\n"
                "        dr = 2.0 * r * dr;\n"
                "        float nx = z.x * z.x - z.y * z.y - z.z * z.z - z.w * z.w;\n"
                "        float ny = 2.0 * z.x * z.y;\n"
                "        float nz = 2.0 * z.x * z.z;\n"
                "        float nw = 2.0 * z.x * z.w;\n"
                "        z = float4(nx, ny, nz, nw) + c;\n"
                "    }\n"
                "    r = max(length(z), 0.0001);\n"
                "    return 0.5 * log(r) * r / max(dr, 0.0001);\n"
                "}");
    f.setExpression("float3 p = float3(input[0], input[1], input[2]) * 1.45;\n"
                    "output[0] = (sdQuaternionJulia(p) - 0.008) / 1.45;");
    return f;
}
