#include "solver/diffusion_solver.hpp"

#include "algorithms/io/checkpoint.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace {

double residual_norm(const std::vector<double>& values) {
    double sum = 0.0;
    for (const double value : values) {
        sum += value * value;
    }
    return std::sqrt(sum / static_cast<double>(values.size()));
}

}  // namespace

DiffusionSolver::DiffusionSolver(DiffusionCase config, const cfdforge_plugin_v1* plugin)
    : config_(std::move(config)), plugin_(plugin) {}

double DiffusionSolver::source_at(double x, double y, double temperature) const {
    if (plugin_ == nullptr || plugin_->volumetric_source == nullptr) {
        return 0.0;
    }
    return plugin_->volumetric_source(x, y, 0.0, temperature);
}

DiffusionResult DiffusionSolver::Run(std::ostream& log) const {
    if (config_.nx < 2 || config_.ny < 2) {
        throw std::invalid_argument("grid must be at least 2x2");
    }
    if (config_.max_iterations < 1) {
        throw std::invalid_argument("max iterations must be positive");
    }
    if (!(config_.tolerance > 0.0)) {
        throw std::invalid_argument("tolerance must be positive");
    }

    const int nx = config_.nx;
    const int ny = config_.ny;
    const double dx = 1.0 / static_cast<double>(nx);
    const double dy = 1.0 / static_cast<double>(ny);
    const double volume = dx * dy;
    const double k = config_.conductivity;
    constexpr double relaxation = 1.7;

    std::vector<double> field(static_cast<std::size_t>(nx * ny), 0.5);
    std::vector<double> delta(static_cast<std::size_t>(nx * ny), 0.0);
    if (!config_.restart_path.empty()) {
        std::vector<cfdforge::algorithms::FieldSnapshot> snapshots;
        if (!cfdforge::algorithms::read_checkpoint(config_.restart_path, snapshots)) {
            throw std::runtime_error("cannot read restart checkpoint: " + config_.restart_path);
        }
        if (snapshots.empty() || snapshots[0].nx != nx || snapshots[0].ny != ny ||
            snapshots[0].values.size() != field.size()) {
            throw std::runtime_error("restart checkpoint dimensions do not match grid");
        }
        field = snapshots[0].values;
    }

    log << std::scientific << std::setprecision(6);
    log << "case " << (config_.job_id.empty() ? "unnamed" : config_.job_id)
        << " grid " << nx << "x" << ny << '\n';
    if (plugin_ != nullptr) {
        log << "plugin " << plugin_->id << " " << plugin_->version << '\n';
    }

    DiffusionResult result;
    for (int iteration = 1; iteration <= config_.max_iterations; ++iteration) {
        double max_delta = 0.0;
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                const std::size_t index = static_cast<std::size_t>(j * nx + i);
                double diagonal = 0.0;
                double rhs = 0.0;

                if (i > 0) {
                    const double conductance = k * dy / dx;
                    diagonal += conductance;
                    rhs += conductance * field[index - 1];
                } else {
                    const double conductance = k * dy / (dx * 0.5);
                    diagonal += conductance;
                    rhs += conductance * config_.left_value;
                }

                if (i + 1 < nx) {
                    const double conductance = k * dy / dx;
                    diagonal += conductance;
                    rhs += conductance * field[index + 1];
                } else {
                    const double conductance = k * dy / (dx * 0.5);
                    diagonal += conductance;
                    rhs += conductance * config_.right_value;
                }

                const double x = (static_cast<double>(i) + 0.5) * dx;
                const double y = (static_cast<double>(j) + 0.5) * dy;
                rhs += source_at(x, y, field[index]) * volume;

                if (diagonal == 0.0) {
                    throw std::runtime_error("zero diagonal in diffusion assembly");
                }
                const double target = rhs / diagonal;
                const double next = field[index] + relaxation * (target - field[index]);
                delta[index] = next - field[index];
                max_delta = std::max(max_delta, std::abs(delta[index]));
                field[index] = next;
            }
        }

        result.iterations = iteration;
        result.residual = residual_norm(delta);
        log << "iter " << iteration << " residual " << result.residual
            << " max_delta " << max_delta << '\n';

        if (result.residual <= config_.tolerance) {
            break;
        }
    }

    result.min_temperature = *std::min_element(field.begin(), field.end());
    result.max_temperature = *std::max_element(field.begin(), field.end());
    result.field_path = write_field(field, log);
    result.summary_path = write_summary(result, log);
    if (!config_.output_dir.empty()) {
        const std::filesystem::path checkpoint_path =
            std::filesystem::path(config_.output_dir) / "checkpoint.bin";
        cfdforge::algorithms::FieldSnapshot snapshot{"temperature", nx, ny, field};
        if (!cfdforge::algorithms::write_checkpoint(checkpoint_path.string(), {snapshot})) {
            throw std::runtime_error("cannot write checkpoint: " + checkpoint_path.string());
        }
    }
    log << "done iterations " << result.iterations << " residual " << result.residual << '\n';
    return result;
}

std::string DiffusionSolver::write_field(const std::vector<double>& field, std::ostream& log) const {
    if (config_.output_dir.empty()) {
        return {};
    }
    std::filesystem::create_directories(config_.output_dir);
    const std::filesystem::path path = std::filesystem::path(config_.output_dir) / "field.csv";
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("cannot write field CSV: " + path.string());
    }
    output << "x,y,temperature\n";
    output << std::fixed << std::setprecision(6);
    const double dx = 1.0 / static_cast<double>(config_.nx);
    const double dy = 1.0 / static_cast<double>(config_.ny);
    for (int j = 0; j < config_.ny; ++j) {
        for (int i = 0; i < config_.nx; ++i) {
            output << (static_cast<double>(i) + 0.5) * dx << ','
                   << (static_cast<double>(j) + 0.5) * dy << ','
                   << field[static_cast<std::size_t>(j * config_.nx + i)] << '\n';
        }
    }
    log << "result " << path.string() << '\n';
    return path.string();
}

std::string DiffusionSolver::write_summary(const DiffusionResult& result, std::ostream& log) const {
    if (config_.output_dir.empty()) {
        return {};
    }
    std::filesystem::create_directories(config_.output_dir);
    const std::filesystem::path path = std::filesystem::path(config_.output_dir) / "summary.json";
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("cannot write summary JSON: " + path.string());
    }
    output << "{\n"
           << "  \"job_id\": \"" << config_.job_id << "\",\n"
           << "  \"iterations\": " << result.iterations << ",\n"
           << "  \"residual\": " << std::scientific << result.residual << ",\n"
           << "  \"min_temperature\": " << result.min_temperature << ",\n"
           << "  \"max_temperature\": " << result.max_temperature << ",\n"
           << "  \"nx\": " << config_.nx << ",\n"
           << "  \"ny\": " << config_.ny << ",\n"
           << "  \"plugin\": \"" << (plugin_ == nullptr ? "" : plugin_->id) << "\"\n"
           << "}\n";
    log << "summary " << path.string() << '\n';
    return path.string();
}
