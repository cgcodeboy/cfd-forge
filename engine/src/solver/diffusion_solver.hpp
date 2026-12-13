#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "cfdforge/plugin/plugin.h"

struct DiffusionCase {
    std::string job_id;
    int nx = 40;
    int ny = 40;
    double conductivity = 1.0;
    double left_value = 1.0;
    double right_value = 0.0;
    int max_iterations = 500;
    double tolerance = 1e-6;
    std::string output_dir;
    std::string restart_path;  // optional checkpoint from a previous run
};

struct DiffusionResult {
    int iterations = 0;
    double residual = 0.0;
    double min_temperature = 0.0;
    double max_temperature = 0.0;
    std::string field_path;
    std::string summary_path;
};

class DiffusionSolver {
public:
    DiffusionSolver(DiffusionCase config, const cfdforge_plugin_v1* plugin);

    DiffusionResult Run(std::ostream& log) const;

private:
    double source_at(double x, double y, double temperature) const;
    std::string write_field(const std::vector<double>& field, std::ostream& log) const;
    std::string write_summary(const DiffusionResult& result, std::ostream& log) const;

    DiffusionCase config_;
    const cfdforge_plugin_v1* plugin_;
};
