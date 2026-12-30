#include "Windows/Generator/Presets/Basic/GyroidSpherePreset.h"

GyroidSpherePreset::GyroidSpherePreset() {}

GyroidSpherePreset::~GyroidSpherePreset() {}

std::string GyroidSpherePreset::getName() const
{
    return "Gyroid Sphere";
}

CADacomb::Formula GyroidSpherePreset::getFormula() const
{
    CADacomb::Formula f;
    f.setName("sdfFormula");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setExpression("float x = input[0];\n"
                    "float y = input[1];\n"
                    "float z = input[2];\n"
                    "float sphereDist = sqrt(x * x + y * y + z * z) - 0.85;\n"
                    "float s = 10.0;\n"
                    "float g = sin(x * s) * cos(y * s) + sin(y * s) * cos(z * s) + sin(z * s) * cos(x * s);\n"
                    "float gyroidDist = (abs(g) - 0.35) / s;\n"
                    "output[0] = max(sphereDist, gyroidDist);");
    return f;
}
