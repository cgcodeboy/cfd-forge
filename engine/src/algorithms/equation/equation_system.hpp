#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/linalg/iterative.hpp"

namespace cfdforge::algorithms {

struct EquationSolveResult {
    bool converged = false;
    int iterations = 0;
    double residual = 0.0;
    std::vector<double> field;
};

// Registry for scalar conservation equations. Each entry owns the transport
// coefficients, boundary set and source terms used by the FVM assembler.
class EquationSystem {
public:
    void add(const std::string& name, ScalarTransport transport);
    bool contains(const std::string& name) const;
    std::size_t size() const { return equations_.size(); }
    std::vector<std::string> names() const;

    const ScalarTransport& transport(const std::string& name) const;
    ScalarSystem assemble(const std::string& name, const std::vector<double>& field) const;
    EquationSolveResult solve(const std::string& name,
                              const std::vector<double>& initial,
                              const linalg::SolverOptions& options) const;

private:
    std::unordered_map<std::string, ScalarTransport> equations_;
};

}  // namespace cfdforge::algorithms
