#pragma once

#include <vector>

#include "algorithms/fvm/scalar_equation.hpp"
#include "algorithms/fvm/transient.hpp"

namespace cfdforge::algorithms {

// Advances a scalar transport equation one time step. Euler and BDF2 are
// implicit; Crank-Nicolson uses the half-step operator form.
std::vector<double> transient_step(const ScalarTransport& transport,
                                   const std::vector<double>& old,
                                   const std::vector<double>& older,
                                   double dt,
                                   TimeScheme scheme);

}  // namespace cfdforge::algorithms
