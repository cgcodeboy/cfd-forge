#pragma once

namespace cfdforge::algorithms {

struct TransitionDiagnostics {
    double intermittency = 0.0;
    double transition_momentum_thickness = 0.0;
    double length_scale = 1.0;
};

// Algebraic gamma-Re_theta transition correlation. This is a reference
// diagnostic, not a full two-equation gamma-Re_theta transport solve.
TransitionDiagnostics transition_diagnostics(double momentum_thickness_reynolds,
                                             double critical_reynolds = 200.0,
                                             double length_scale = 1.0);

// Intermittency source used to blend laminar and turbulent production.
double transition_production_factor(double intermittency);

}  // namespace cfdforge::algorithms
