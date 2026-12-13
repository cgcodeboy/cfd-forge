#include "algorithms/equation/equation_system.hpp"

#include <algorithm>
#include <stdexcept>

namespace cfdforge::algorithms {

void EquationSystem::add(const std::string& name, ScalarTransport transport) {
    if (name.empty()) throw std::invalid_argument("equation name is empty");
    if (transport.mesh == nullptr) throw std::invalid_argument("equation mesh is null");
    if (equations_.find(name) != equations_.end()) {
        throw std::invalid_argument("equation already exists: " + name);
    }
    equations_.emplace(name, std::move(transport));
}

bool EquationSystem::contains(const std::string& name) const {
    return equations_.find(name) != equations_.end();
}

std::vector<std::string> EquationSystem::names() const {
    std::vector<std::string> result;
    result.reserve(equations_.size());
    for (const auto& [name, _] : equations_) result.push_back(name);
    std::sort(result.begin(), result.end());
    return result;
}

const ScalarTransport& EquationSystem::transport(const std::string& name) const {
    auto it = equations_.find(name);
    if (it == equations_.end()) throw std::out_of_range("equation not found: " + name);
    return it->second;
}

ScalarSystem EquationSystem::assemble(const std::string& name,
                                      const std::vector<double>& field) const {
    return assemble_scalar_transport(transport(name), field);
}

EquationSolveResult EquationSystem::solve(const std::string& name,
                                          const std::vector<double>& initial,
                                          const linalg::SolverOptions& options) const {
    const ScalarTransport& equation = transport(name);
    const std::size_t count = static_cast<std::size_t>(equation.mesh->cell_count());
    if (initial.size() != count) throw std::invalid_argument("initial field size does not match mesh");
    const ScalarSystem system = assemble(name, initial);
    EquationSolveResult result;
    result.field = initial;
    const auto solver = linalg::bicgstab(system.matrix, system.rhs, result.field, options);
    result.converged = solver.converged;
    result.iterations = solver.iterations;
    result.residual = solver.residual;
    return result;
}

}  // namespace cfdforge::algorithms
