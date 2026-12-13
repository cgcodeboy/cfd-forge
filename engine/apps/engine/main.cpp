#include <algorithm>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "algorithms/combustion/reacting.hpp"
#include "algorithms/compressible/euler1d.hpp"
#include "algorithms/heat/energy.hpp"
#include "algorithms/io/checkpoint.hpp"
#include "algorithms/flow/projection.hpp"
#include "algorithms/flow/simple.hpp"
#include "algorithms/turbulence/k_epsilon.hpp"
#include "algorithms/turbulence/sst.hpp"
#include "plugin/model_loader.hpp"
#include "plugin/plugin_loader.hpp"
#include "solver/diffusion_solver.hpp"

namespace {

using cfdforge::algorithms::Euler1DOptions;
using cfdforge::algorithms::Euler1DState;

struct Arguments {
    DiffusionCase config;
    std::string plugin_path;
    std::string model_plugin_path;
    std::string mode = "diffusion";
    double viscosity = 0.01;
    double dt = 0.001;
    double end_time = 0.2;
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
        << "  --restart <path>    restart from a diffusion checkpoint\n"
        << "  --plugin <path>     load a source-term plugin\n"
        << "  --model-plugin <path> load a physical model plugin\n"
        << "  --mode <name>       diffusion | projection | simple | k-epsilon | sst | euler | energy | reacting\n"
        << "  --viscosity <v>     flow viscosity (default 0.01)\n"
        << "  --dt <value>        flow time step (default 0.001)\n"
        << "  --end-time <value>  compressible end time (default 0.2)\n"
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
            } else if (flag == "--restart" && next_value(argc, argv, i, value)) {
                arguments.config.restart_path = value;
            } else if (flag == "--plugin" && next_value(argc, argv, i, value)) {
                arguments.plugin_path = value;
            } else if (flag == "--model-plugin" && next_value(argc, argv, i, value)) {
                arguments.model_plugin_path = value;
            } else if (flag == "--mode" && next_value(argc, argv, i, value)) {
                arguments.mode = value;
            } else if (flag == "--viscosity" && next_value(argc, argv, i, value)) {
                arguments.viscosity = std::stod(value);
            } else if (flag == "--dt" && next_value(argc, argv, i, value)) {
                arguments.dt = std::stod(value);
            } else if (flag == "--end-time" && next_value(argc, argv, i, value)) {
                arguments.end_time = std::stod(value);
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

void write_flow_summary(const std::string& output_dir, const std::string& job_id,
                        const std::string& mode, int iterations, double residual) {
    if (output_dir.empty()) return;
    std::filesystem::create_directories(output_dir);
    std::ofstream output(std::filesystem::path(output_dir) / "summary.json");
    output << "{\n"
           << "  \"job_id\": \"" << job_id << "\",\n"
           << "  \"mode\": \"" << mode << "\",\n"
           << "  \"iterations\": " << iterations << ",\n"
           << "  \"residual\": " << std::scientific << residual << "\n"
           << "}\n";
}

int run_flow(const Arguments& arguments, const cfdforge_model_v1* model) {
    const auto& config = arguments.config;
    const cfdforge::algorithms::StructuredMesh2D mesh(config.nx, config.ny);
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case " << (config.job_id.empty() ? "unnamed" : config.job_id)
              << " mode " << arguments.mode << " grid " << config.nx << "x" << config.ny << '\n';

    if (arguments.mode == "projection") {
        cfdforge::algorithms::FlowField2D state;
        state.u.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
        state.v.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
        state.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
        cfdforge::algorithms::ProjectionOptions options;
        options.dt = arguments.dt;
        options.viscosity = arguments.viscosity;
        if (model != nullptr && model->effective_viscosity != nullptr) {
            options.viscosity = std::max(1e-12, model->effective_viscosity(1.0, arguments.viscosity, 1.0, 1.0, 1.0));
        }
        if (!config.restart_path.empty()) {
            std::vector<cfdforge::algorithms::FieldSnapshot> snapshots;
            if (!cfdforge::algorithms::read_checkpoint(config.restart_path, snapshots) || snapshots.size() != 3) {
                std::cerr << "restart_error cannot read projection checkpoint\n";
                return 2;
            }
            if (snapshots[0].values.size() != state.u.size() ||
                snapshots[1].values.size() != state.v.size() ||
                snapshots[2].values.size() != state.p.size()) {
                std::cerr << "restart_error projection checkpoint dimensions\n";
                return 2;
            }
            state.u = snapshots[0].values;
            state.v = snapshots[1].values;
            state.p = snapshots[2].values;
        }
        int iterations = 0;
        double residual = 0.0;
        for (int iteration = 1; iteration <= config.max_iterations; ++iteration) {
            state = cfdforge::algorithms::projection_step(mesh, state, options);
            residual = cfdforge::algorithms::divergence(mesh, state);
            iterations = iteration;
            std::cout << "iter " << iteration << " residual " << residual << '\n';
            if (residual <= config.tolerance) break;
        }
        write_flow_summary(config.output_dir, config.job_id, arguments.mode, iterations, residual);
        if (!config.output_dir.empty()) {
            std::filesystem::create_directories(config.output_dir);
            std::vector<cfdforge::algorithms::FieldSnapshot> snapshots = {
                {"u", mesh.nx, mesh.ny, state.u},
                {"v", mesh.nx, mesh.ny, state.v},
                {"p", mesh.nx, mesh.ny, state.p},
            };
            if (!cfdforge::algorithms::write_checkpoint(
                    (std::filesystem::path(config.output_dir) / "checkpoint.bin").string(), snapshots)) {
                std::cerr << "checkpoint_error cannot write projection checkpoint\n";
                return 2;
            }
        }
        std::cout << "done iterations " << iterations << " residual " << residual << '\n';
        return residual <= config.tolerance ? 0 : 1;
    }

    cfdforge::algorithms::StaggeredFlow2D state;
    state.u.assign(static_cast<std::size_t>((mesh.nx + 1) * mesh.ny), 0.0);
    state.v.assign(static_cast<std::size_t>(mesh.nx * (mesh.ny + 1)), 0.0);
    state.p.assign(static_cast<std::size_t>(mesh.cell_count()), 0.0);
    cfdforge::algorithms::SimpleOptions options;
    options.viscosity = arguments.viscosity;
    if (model != nullptr && model->effective_viscosity != nullptr) {
        options.viscosity_field.resize(static_cast<std::size_t>(mesh.cell_count()));
        for (std::size_t p = 0; p < options.viscosity_field.size(); ++p) {
            options.viscosity_field[p] = std::max(
                1e-12, model->effective_viscosity(1.0, arguments.viscosity, 1.0, 1.0, 1.0));
        }
    }
    options.max_iterations = config.max_iterations;
    options.tolerance = config.tolerance;
    options.restart_path = config.restart_path;
    if (!config.output_dir.empty()) {
        options.checkpoint_path = (std::filesystem::path(config.output_dir) / "checkpoint.bin").string();
    }
    const auto result = cfdforge::algorithms::solve_simple(mesh, state, options);
    std::cout << "iter " << result.iterations << " residual " << result.continuity << '\n';
    write_flow_summary(config.output_dir, config.job_id, arguments.mode, result.iterations,
                       result.continuity);
    std::cout << "done iterations " << result.iterations << " residual " << result.continuity << '\n';
    return result.converged ? 0 : 1;
}

int run_energy(const Arguments& arguments, const cfdforge_model_v1* model,
               const cfdforge_plugin_v1* plugin) {
    const auto& config = arguments.config;
    const cfdforge::algorithms::StructuredMesh2D mesh(config.nx, config.ny);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    cfdforge::algorithms::EnergyOptions options;
    options.conductivity.assign(count, 1.0);
    if (model != nullptr && model->thermal_conductivity != nullptr) {
        for (std::size_t p = 0; p < count; ++p) {
            options.conductivity[p] = std::max(1e-12, model->thermal_conductivity(300.0));
        }
    }
    options.u.assign(count, 0.0);
    options.v.assign(count, 0.0);
    options.plugin = plugin;
    options.restart_path = config.restart_path;
    if (!config.output_dir.empty()) {
        options.checkpoint_path = (std::filesystem::path(config.output_dir) / "checkpoint.bin").string();
    }
    options.boundaries.west = {cfdforge::algorithms::BoundaryType::Dirichlet, 0.0};
    options.boundaries.east = {cfdforge::algorithms::BoundaryType::Dirichlet, 1.0};
    std::vector<double> initial(count, 0.0);
    const auto temperature = cfdforge::algorithms::solve_energy(mesh, options, initial);
    double residual = 0.0;
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            residual = std::max(residual, std::abs(
                temperature[static_cast<std::size_t>(mesh.index(i, j))] - mesh.x_center(i)));
        }
    }
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case " << (config.job_id.empty() ? "unnamed" : config.job_id)
              << " mode energy grid " << config.nx << "x" << config.ny << '\n';
    std::cout << "iter 1 residual " << residual << '\n';
    write_flow_summary(config.output_dir, config.job_id, "energy", 1, residual);
    std::cout << "done iterations 1 residual " << residual << '\n';
    return residual <= config.tolerance ? 0 : 1;
}

int run_reacting(const Arguments& arguments, const cfdforge_model_v1* model,
                 const cfdforge_plugin_v1* plugin) {
    const auto& config = arguments.config;
    const cfdforge::algorithms::StructuredMesh2D mesh(config.nx, config.ny);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    cfdforge::algorithms::ReactingOptions options;
    options.species.u.assign(count, 0.0);
    options.species.v.assign(count, 0.0);
    options.species.boundaries.west = {cfdforge::algorithms::BoundaryType::Dirichlet, 0.1};
    options.energy.conductivity.assign(count, 0.1);
    if (model != nullptr && model->thermal_conductivity != nullptr) {
        for (std::size_t p = 0; p < count; ++p) {
            options.energy.conductivity[p] = std::max(1e-12, model->thermal_conductivity(1000.0));
        }
    }
    options.energy.u.assign(count, 0.0);
    options.energy.v.assign(count, 0.0);
    options.energy.plugin = plugin;
    options.energy.boundaries.west = {cfdforge::algorithms::BoundaryType::Dirichlet, 1000.0};
    options.energy.boundaries.east = {cfdforge::algorithms::BoundaryType::Dirichlet, 1000.0};
    options.energy.boundaries.south = {cfdforge::algorithms::BoundaryType::Dirichlet, 1000.0};
    options.energy.boundaries.north = {cfdforge::algorithms::BoundaryType::Dirichlet, 1000.0};
    options.iterations = 3;
    std::vector<double> fuel(count, 0.1);
    std::vector<double> temperature(count, 1000.0);
    if (!config.restart_path.empty()) {
        std::vector<cfdforge::algorithms::FieldSnapshot> snapshots;
        if (!cfdforge::algorithms::read_checkpoint(config.restart_path, snapshots) || snapshots.size() != 2) {
            std::cerr << "restart_error cannot read reacting checkpoint\n";
            return 2;
        }
        if (snapshots[0].values.size() != count || snapshots[1].values.size() != count) {
            std::cerr << "restart_error reacting checkpoint dimensions\n";
            return 2;
        }
        fuel = snapshots[0].values;
        temperature = snapshots[1].values;
    }
    const auto result = cfdforge::algorithms::solve_reacting(mesh, options, fuel, temperature);
    double residual = 0.0;
    for (std::size_t p = 0; p < count; ++p) {
        residual = std::max(residual, std::abs(result.fuel[p] - fuel[p]));
    }
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case " << (config.job_id.empty() ? "unnamed" : config.job_id)
              << " mode reacting grid " << config.nx << "x" << config.ny << '\n';
    std::cout << "iter 3 residual " << residual << '\n';
    write_flow_summary(config.output_dir, config.job_id, "reacting", 3, residual);
    if (!config.output_dir.empty()) {
        if (!cfdforge::algorithms::write_checkpoint(
                (std::filesystem::path(config.output_dir) / "checkpoint.bin").string(),
                {{"fuel", config.nx, config.ny, result.fuel},
                 {"temperature", config.nx, config.ny, result.temperature}})) {
            std::cerr << "checkpoint_error cannot write reacting checkpoint\n";
            return 2;
        }
    }
    std::cout << "done iterations 3 residual " << residual << '\n';
    return 0;
}

int run_compressible(const Arguments& arguments) {
    const auto& config = arguments.config;
    const int n = std::max(config.nx, 8);
    Euler1DState state;
    state.gamma = 1.4;
    state.density.assign(static_cast<std::size_t>(n), 1.0);
    state.momentum.assign(static_cast<std::size_t>(n), 0.0);
    state.energy.assign(static_cast<std::size_t>(n), 1.0 / 0.4);
    for (int i = n / 2; i < n; ++i) {
        state.density[static_cast<std::size_t>(i)] = 0.125;
        state.energy[static_cast<std::size_t>(i)] = 0.1 / 0.4;
    }
    Euler1DOptions options;
    options.dx = 1.0 / static_cast<double>(n);
    options.cfl = 0.4;
    options.end_time = arguments.end_time;
    options.max_steps = 10000;
    options.muscl = true;
    const auto result = advance_euler1d(state, options);
    const double residual = result.completed ? 0.0 : 1.0;
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case " << (config.job_id.empty() ? "unnamed" : config.job_id)
              << " mode euler grid " << n << "x1" << '\n';
    std::cout << "iter " << result.steps << " residual " << residual << '\n';
    write_flow_summary(config.output_dir, config.job_id, "euler", result.steps, residual);
    std::cout << "done iterations " << result.steps << " residual " << residual << '\n';
    return result.completed ? 0 : 1;
}

int run_turbulence(const Arguments& arguments, const cfdforge_plugin_v1* plugin) {
    const auto& config = arguments.config;
    const cfdforge::algorithms::StructuredMesh2D mesh(config.nx, config.ny);
    const std::size_t count = static_cast<std::size_t>(mesh.cell_count());
    std::vector<double> u(count, 0.0), v(count, 0.0);
    for (int j = 0; j < mesh.ny; ++j) {
        for (int i = 0; i < mesh.nx; ++i) {
            u[static_cast<std::size_t>(mesh.index(i, j))] = mesh.y_center(j);
        }
    }
    std::vector<double> k(count, 1.0);
    std::vector<double> omega(count, 10.0);
    std::vector<double> epsilon(count, 1.0);
    if (!config.restart_path.empty()) {
        std::vector<cfdforge::algorithms::FieldSnapshot> snapshots;
        if (!cfdforge::algorithms::read_checkpoint(config.restart_path, snapshots) || snapshots.size() != 2) {
            std::cerr << "restart_error cannot read turbulence checkpoint\n";
            return 2;
        }
        if (snapshots[0].values.size() != count || snapshots[1].values.size() != count) {
            std::cerr << "restart_error turbulence checkpoint dimensions\n";
            return 2;
        }
        k = snapshots[0].values;
        if (arguments.mode == "k-epsilon") epsilon = snapshots[1].values;
        else omega = snapshots[1].values;
    }
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case " << (config.job_id.empty() ? "unnamed" : config.job_id)
              << " mode " << arguments.mode << " grid " << config.nx << "x" << config.ny << '\n';
    if (arguments.mode == "k-epsilon") {
        cfdforge::algorithms::KEpsilonOptions options;
        options.molecular_viscosity = arguments.viscosity;
        options.max_iterations = config.max_iterations;
        options.plugin = plugin;
        const auto result = cfdforge::algorithms::solve_k_epsilon(mesh, u, v, k, epsilon, options);
        std::cout << "iter " << result.iterations << " residual " << result.residual << '\n';
        write_flow_summary(config.output_dir, config.job_id, arguments.mode, result.iterations,
                           result.residual);
        if (!config.output_dir.empty()) {
            const std::string k_name = "k";
            const std::string second_name = "epsilon";
            if (!cfdforge::algorithms::write_checkpoint(
                    (std::filesystem::path(config.output_dir) / "checkpoint.bin").string(),
                    {{k_name, config.nx, config.ny, k}, {second_name, config.nx, config.ny, epsilon}})) {
                std::cerr << "checkpoint_error cannot write turbulence checkpoint\n";
                return 2;
            }
        }
        std::cout << "done iterations " << result.iterations << " residual " << result.residual << '\n';
        return result.residual <= config.tolerance ? 0 : 1;
    }
    cfdforge::algorithms::SSTOptions options;
    options.molecular_viscosity = arguments.viscosity;
    options.max_iterations = config.max_iterations;
    options.plugin = plugin;
    const auto result = cfdforge::algorithms::solve_sst(mesh, u, v, k, omega, options);
    std::cout << "iter " << result.iterations << " residual " << result.residual << '\n';
    write_flow_summary(config.output_dir, config.job_id, arguments.mode, result.iterations,
                       result.residual);
    if (!config.output_dir.empty()) {
        const std::string second_name = "omega";
        if (!cfdforge::algorithms::write_checkpoint(
                (std::filesystem::path(config.output_dir) / "checkpoint.bin").string(),
                {{"k", config.nx, config.ny, k}, {second_name, config.nx, config.ny, omega}})) {
            std::cerr << "checkpoint_error cannot write turbulence checkpoint\n";
            return 2;
        }
    }
    std::cout << "done iterations " << result.iterations << " residual " << result.residual << '\n';
    return result.residual <= config.tolerance ? 0 : 1;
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
    ModelLoader model_loader;
    if (!arguments.model_plugin_path.empty()) {
        std::string error;
        if (!model_loader.Load(arguments.model_plugin_path, error)) {
            std::cerr << "model_plugin_error " << error << '\n';
            return 2;
        }
        std::cout << "model_loaded " << model_loader.Get()->id << ' '
                  << model_loader.Get()->version << '\n';
    }

    try {
        if (arguments.mode == "diffusion") {
            DiffusionSolver solver(arguments.config, loader.Get());
            const DiffusionResult result = solver.Run(std::cout);
            if (result.residual > arguments.config.tolerance) {
                std::cerr << "not_converged iterations " << result.iterations
                          << " residual " << result.residual << '\n';
                return 1;
            }
            return 0;
        }
        if (arguments.mode == "projection" || arguments.mode == "simple") {
            return run_flow(arguments, model_loader.Get());
        }
        if (arguments.mode == "k-epsilon" || arguments.mode == "sst") {
            return run_turbulence(arguments, loader.Get());
        }
        if (arguments.mode == "euler") {
            return run_compressible(arguments);
        }
        if (arguments.mode == "energy") {
            return run_energy(arguments, model_loader.Get(), loader.Get());
        }
        if (arguments.mode == "reacting") {
            return run_reacting(arguments, model_loader.Get(), loader.Get());
        }
        std::cerr << "unknown mode: " << arguments.mode << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "engine_error " << error.what() << '\n';
        return 2;
    }
}
