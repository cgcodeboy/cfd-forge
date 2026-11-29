#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#include "plugin/plugin_loader.hpp"
#include "solver/diffusion_solver.hpp"

namespace {

struct Arguments {
    DiffusionCase config;
    std::string plugin_path;
};

void print_usage(std::ostream& out) {
    out << "cfd-forge engine 0.1.0\n"
        << "usage: cfdforge_engine [options]\n"
        << "  --job-id <id>       job identifier written to outputs\n"
        << "  --nx <n>            cells in x (default 40)\n"
        << "  --ny <n>            cells in y (default 40)\n"
        << "  --max-iter <n>      maximum outer iterations (default 500)\n"
        << "  --tol <value>       residual tolerance (default 1e-6)\n"
        << "  --output <dir>      result directory (default ./output)\n"
        << "  --plugin <path>     load a plugin shared library\n"
        << "  --help              show this help\n";
}

bool next_value(int argc, char** argv, int& index, std::string& value) {
    if (index + 1 >= argc) {
        return false;
    }
    value = argv[++index];
    return true;
}

bool parse_arguments(int argc, char** argv, Arguments& arguments) {
    arguments.config.output_dir = "output";
    for (int i = 1; i < argc; ++i) {
        const std::string flag = argv[i];
        std::string value;
        try {
            if (flag == "--job-id" && next_value(argc, argv, i, value)) {
                arguments.config.job_id = value;
            } else if (flag == "--nx" && next_value(argc, argv, i, value)) {
                arguments.config.nx = std::stoi(value);
            } else if (flag == "--ny" && next_value(argc, argv, i, value)) {
                arguments.config.ny = std::stoi(value);
            } else if (flag == "--max-iter" && next_value(argc, argv, i, value)) {
                arguments.config.max_iterations = std::stoi(value);
            } else if (flag == "--tol" && next_value(argc, argv, i, value)) {
                arguments.config.tolerance = std::stod(value);
            } else if (flag == "--output" && next_value(argc, argv, i, value)) {
                arguments.config.output_dir = value;
            } else if (flag == "--plugin" && next_value(argc, argv, i, value)) {
                arguments.plugin_path = value;
            } else if (flag == "--help" || flag == "-h") {
                print_usage(std::cout);
                std::exit(0);
            } else {
                std::cerr << "unknown or incomplete argument: " << flag << '\n';
                return false;
            }
        } catch (const std::exception& error) {
            std::cerr << "invalid value for " << flag << ": " << error.what() << '\n';
            return false;
        }
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Arguments arguments;
    if (!parse_arguments(argc, argv, arguments)) {
        print_usage(std::cerr);
        return 2;
    }

    std::cout << "cfd-forge engine 0.1.0\n";
    PluginLoader loader;
    if (!arguments.plugin_path.empty()) {
        std::string error;
        if (!loader.Load(arguments.plugin_path, error)) {
            std::cerr << "plugin_error " << error << '\n';
            return 2;
        }
        std::cout << "plugin_loaded " << loader.Get()->id << ' ' << loader.Get()->version << '\n';
    }

    try {
        DiffusionSolver solver(arguments.config, loader.Get());
        const DiffusionResult result = solver.Run(std::cout);
        if (result.residual > arguments.config.tolerance) {
            std::cerr << "not_converged iterations " << result.iterations
                      << " residual " << result.residual << '\n';
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "engine_error " << error.what() << '\n';
        return 2;
    }
}
