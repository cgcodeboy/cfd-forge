add_library(cfdforge_algorithms STATIC
    linalg/csr.cpp
    linalg/iterative.cpp
    fvm/convection.cpp
    fvm/gradient.cpp
    fvm/scalar_equation.cpp
    fvm/transient_solver.cpp
    fvm/non_orthogonal.cpp
    compressible/euler1d.cpp
    compressible/euler2d.cpp
    compressible/euler3d.cpp
    multiphase/vof.cpp
    multiphase/two_fluid.cpp
    multiphase/two_fluid_1d.cpp
    heat/energy.cpp
    heat/radiation_energy.cpp
    combustion/species.cpp
    combustion/reactor.cpp
    combustion/reacting.cpp
    combustion/mechanism.cpp
    combustion/species_transport.cpp
    radiation/p1.cpp
    radiation/do.cpp
    radiation/s2s.cpp
    mesh/overset.cpp
    mesh/chimera.cpp
    mesh/motion.cpp
    mesh/amr.cpp
    coupling/mapping.cpp
    coupling/external.cpp
    optimization/doe.cpp
    flow/projection.cpp
    flow/simple.cpp
    functional/functionals.cpp
    field/field.cpp
    material/material.cpp
    industry/kpi.cpp
    equation/equation_system.cpp
    boundary/registry.cpp
    mesh/region.cpp
    mesh/block_mesh.cpp
    mesh/refine.cpp
    mesh/unstructured_mesh.cpp
    mesh/cad_repair.cpp
    mesh/boundary_layer.cpp
    mesh/unstructured_fvm.cpp
    turbulence/k_epsilon.cpp
    turbulence/sst.cpp
    turbulence/spalart_allmaras.cpp
    turbulence/transition.cpp
    turbulence/transition_transport.cpp
    linalg/multigrid.cpp
    linalg/amg.cpp
    parallel/partition.cpp
    io/checkpoint.cpp
    io/field_io.cpp
    verification/vv.cpp
    multiphase/euler_euler.cpp
    coupling/fsi.cpp
    coupling/partitioned.cpp
)

target_include_directories(cfdforge_algorithms PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/.." PUBLIC "${CFDFORGE_SDK_INCLUDE_DIR}")
target_compile_features(cfdforge_algorithms PUBLIC cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cfdforge_algorithms PRIVATE -Wall -Wextra -Wpedantic)
endif()
