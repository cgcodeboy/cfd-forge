#pragma once

namespace cfdforge::algorithms {

struct ChtInterfaceResult {
    bool converged = false;
    int iterations = 0;
    double interface_temperature = 0.0;
    double heat_flux = 0.0;
};

// Partitioned conjugate-heat-transfer interface iteration between two
// series resistances. The interface temperature is updated until the two
// side heat fluxes balance.
ChtInterfaceResult solve_cht_interface(double conductivity_a, double thickness_a,
                                       double conductivity_b, double thickness_b,
                                       double temperature_a, double temperature_b,
                                       double tolerance = 1e-8, int max_iterations = 200,
                                       double relaxation = 0.5);

struct FsiPartitionedResult {
    bool converged = false;
    int steps = 0;
    double displacement = 0.0;
    double velocity = 0.0;
};

// Weakly coupled spring-mass FSI reference: fluid force is applied for a
// sequence of steps and the structural state is advanced explicitly.
FsiPartitionedResult solve_fsi_spring(double mass, double stiffness, double damping,
                                      double force, double dt, int steps,
                                      double displacement_tolerance = 1e-9);

}  // namespace cfdforge::algorithms
