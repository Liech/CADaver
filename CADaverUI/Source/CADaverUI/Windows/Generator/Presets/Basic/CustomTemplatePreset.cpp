#include "Windows/Generator/Presets/Basic/CustomTemplatePreset.h"

CustomTemplatePreset::CustomTemplatePreset() {}

CustomTemplatePreset::~CustomTemplatePreset() {}

std::string CustomTemplatePreset::getName() const
{
    return "Custom (Default Template)";
}

CADacomb::Formula CustomTemplatePreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float sdSphere(float3 p, float r)\n"
                "{\n"
                "    return length(p) - r;\n"
                "}");
    f.setExpression("// input[0..2] are (x, y, z) in [-1, 1].\n"
                    "// Set output[0] < 0 inside the volume (SDF enables automatic octree pruning).\n"
                    "float3 p = float3(input[0], input[1], input[2]);\n"
                    "output[0] = sdSphere(p, 0.65);");
    return f;
}
