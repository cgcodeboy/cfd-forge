#include <iostream>

#include "plugin/model_loader.hpp"
#include "plugin/plugin_loader.hpp"

int main(int argc, char** argv) {
    if (argc != 3) return 1;
    PluginLoader source_loader;
    std::string error;
    if (!source_loader.Load(argv[1], error)) return 2;
    if (source_loader.Get() == nullptr || source_loader.Get()->id == nullptr) return 3;
    if (std::string(source_loader.Get()->id) != "test.source") return 4;
    if (source_loader.Load("/does/not/exist.so", error)) return 5;

    ModelLoader model_loader;
    if (!model_loader.Load(argv[2], error)) return 6;
    if (model_loader.Get() == nullptr || std::string(model_loader.Get()->id) != "test.model") return 7;
    if (model_loader.Get()->thermal_conductivity(300.0) != 0.5) return 8;
    if (model_loader.Load("/does/not/exist.so", error)) return 9;
    return 0;
}
