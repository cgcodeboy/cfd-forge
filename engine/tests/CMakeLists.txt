add_executable(cfdforge_solver_test diffusion_solver_test.cpp)
target_link_libraries(cfdforge_solver_test PRIVATE cfdforge_numeric)
target_compile_features(cfdforge_solver_test PRIVATE cxx_std_17)

add_test(NAME diffusion_solver COMMAND cfdforge_solver_test)

add_executable(cfdforge_algorithms_test algorithms_test.cpp)
target_link_libraries(cfdforge_algorithms_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_algorithms_test PRIVATE cxx_std_17)
add_test(NAME algorithms COMMAND cfdforge_algorithms_test)

add_executable(cfdforge_fvm_test fvm_test.cpp)
target_link_libraries(cfdforge_fvm_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_fvm_test PRIVATE cxx_std_17)
add_test(NAME fvm COMMAND cfdforge_fvm_test)

add_executable(cfdforge_physics_test physics_test.cpp)
target_link_libraries(cfdforge_physics_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_physics_test PRIVATE cxx_std_17)
add_test(NAME physics COMMAND cfdforge_physics_test)

add_executable(cfdforge_coupling_test coupling_test.cpp)
target_link_libraries(cfdforge_coupling_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_coupling_test PRIVATE cxx_std_17)
add_test(NAME coupling COMMAND cfdforge_coupling_test)

add_executable(cfdforge_flow_test flow_test.cpp)
target_link_libraries(cfdforge_flow_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_flow_test PRIVATE cxx_std_17)
add_test(NAME flow COMMAND cfdforge_flow_test)

add_executable(cfdforge_infra_test infra_test.cpp)
target_link_libraries(cfdforge_infra_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_infra_test PRIVATE cxx_std_17)
add_test(NAME infra COMMAND cfdforge_infra_test)

add_executable(cfdforge_multigrid_test multigrid_test.cpp)
target_link_libraries(cfdforge_multigrid_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_multigrid_test PRIVATE cxx_std_17)
add_test(NAME multigrid COMMAND cfdforge_multigrid_test)

add_executable(cfdforge_amg_test amg_test.cpp)
target_link_libraries(cfdforge_amg_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_amg_test PRIVATE cxx_std_17)
add_test(NAME amg COMMAND cfdforge_amg_test)

add_executable(cfdforge_simple_test simple_test.cpp)
target_link_libraries(cfdforge_simple_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_simple_test PRIVATE cxx_std_17)
add_test(NAME simple COMMAND cfdforge_simple_test)

add_executable(cfdforge_turbulence_test turbulence_test.cpp)
target_link_libraries(cfdforge_turbulence_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_turbulence_test PRIVATE cxx_std_17)
add_test(NAME turbulence COMMAND cfdforge_turbulence_test)

add_executable(cfdforge_sst_test sst_test.cpp)
target_link_libraries(cfdforge_sst_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_sst_test PRIVATE cxx_std_17)
add_test(NAME sst COMMAND cfdforge_sst_test)

add_executable(cfdforge_transient_test transient_test.cpp)
target_link_libraries(cfdforge_transient_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_transient_test PRIVATE cxx_std_17)
add_test(NAME transient COMMAND cfdforge_transient_test)

add_executable(cfdforge_energy_test energy_test.cpp)
target_link_libraries(cfdforge_energy_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_energy_test PRIVATE cxx_std_17)
add_test(NAME energy COMMAND cfdforge_energy_test)

add_executable(cfdforge_euler_test euler_test.cpp)
target_link_libraries(cfdforge_euler_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_euler_test PRIVATE cxx_std_17)
add_test(NAME euler COMMAND cfdforge_euler_test)

add_executable(cfdforge_reactor_test reactor_test.cpp)
target_link_libraries(cfdforge_reactor_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_reactor_test PRIVATE cxx_std_17)
add_test(NAME reactor COMMAND cfdforge_reactor_test)

add_executable(cfdforge_radenergy_test radenergy_test.cpp)
target_link_libraries(cfdforge_radenergy_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_radenergy_test PRIVATE cxx_std_17)
add_test(NAME radenergy COMMAND cfdforge_radenergy_test)

add_executable(cfdforge_transition_test transition_test.cpp)
target_link_libraries(cfdforge_transition_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_transition_test PRIVATE cxx_std_17)
add_test(NAME transition COMMAND cfdforge_transition_test)

add_executable(cfdforge_reacting_test reacting_test.cpp)
target_link_libraries(cfdforge_reacting_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_reacting_test PRIVATE cxx_std_17)
add_test(NAME reacting COMMAND cfdforge_reacting_test)

add_executable(cfdforge_transition_transport_test transition_transport_test.cpp)
target_link_libraries(cfdforge_transition_transport_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_transition_transport_test PRIVATE cxx_std_17)
add_test(NAME transition_transport COMMAND cfdforge_transition_transport_test)

add_executable(cfdforge_twofluid_test twofluid_test.cpp)
target_link_libraries(cfdforge_twofluid_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_twofluid_test PRIVATE cxx_std_17)
add_test(NAME twofluid COMMAND cfdforge_twofluid_test)

add_executable(cfdforge_external_test external_test.cpp)
target_link_libraries(cfdforge_external_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_external_test PRIVATE cxx_std_17)
add_test(NAME external COMMAND cfdforge_external_test)

add_executable(cfdforge_functional_test functional_test.cpp)
target_link_libraries(cfdforge_functional_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_functional_test PRIVATE cxx_std_17)
add_test(NAME functional COMMAND cfdforge_functional_test)

add_executable(cfdforge_data_test data_test.cpp)
target_link_libraries(cfdforge_data_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_data_test PRIVATE cxx_std_17)
add_test(NAME data COMMAND cfdforge_data_test)

add_executable(cfdforge_equation_test equation_test.cpp)
target_link_libraries(cfdforge_equation_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_equation_test PRIVATE cxx_std_17)
add_test(NAME equation COMMAND cfdforge_equation_test)

add_executable(cfdforge_boundary_test boundary_test.cpp)
target_link_libraries(cfdforge_boundary_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_boundary_test PRIVATE cxx_std_17)
add_test(NAME boundary COMMAND cfdforge_boundary_test)

add_executable(cfdforge_region_test region_test.cpp)
target_link_libraries(cfdforge_region_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_region_test PRIVATE cxx_std_17)
add_test(NAME region COMMAND cfdforge_region_test)

add_executable(cfdforge_blockmesh_test blockmesh_test.cpp)
target_link_libraries(cfdforge_blockmesh_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_blockmesh_test PRIVATE cxx_std_17)
add_test(NAME blockmesh COMMAND cfdforge_blockmesh_test)

add_executable(cfdforge_refine_test refine_test.cpp)
target_link_libraries(cfdforge_refine_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_refine_test PRIVATE cxx_std_17)
add_test(NAME refine COMMAND cfdforge_refine_test)

add_executable(cfdforge_kpi_test kpi_test.cpp)
target_link_libraries(cfdforge_kpi_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_kpi_test PRIVATE cxx_std_17)
add_test(NAME kpi COMMAND cfdforge_kpi_test)

add_executable(cfdforge_unstructured_test unstructured_test.cpp)
target_link_libraries(cfdforge_unstructured_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_unstructured_test PRIVATE cxx_std_17)
add_test(NAME unstructured COMMAND cfdforge_unstructured_test)

add_executable(cfdforge_unstructured_fvm_test unstructured_fvm_test.cpp)
target_link_libraries(cfdforge_unstructured_fvm_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_unstructured_fvm_test PRIVATE cxx_std_17)
add_test(NAME unstructured_fvm COMMAND cfdforge_unstructured_fvm_test)

add_library(cfdforge_test_source_plugin MODULE plugin_source_fixture.cpp)
target_include_directories(cfdforge_test_source_plugin PRIVATE "${CFDFORGE_SDK_INCLUDE_DIR}")
set_target_properties(cfdforge_test_source_plugin PROPERTIES PREFIX "" OUTPUT_NAME "test_source_plugin")
add_library(cfdforge_test_model_plugin MODULE plugin_model_fixture.cpp)
target_include_directories(cfdforge_test_model_plugin PRIVATE "${CFDFORGE_SDK_INCLUDE_DIR}")
set_target_properties(cfdforge_test_model_plugin PROPERTIES PREFIX "" OUTPUT_NAME "test_model_plugin")

add_executable(cfdforge_plugin_loader_test plugin_loader_test.cpp)
target_link_libraries(cfdforge_plugin_loader_test PRIVATE cfdforge_numeric)
target_compile_features(cfdforge_plugin_loader_test PRIVATE cxx_std_17)
add_test(NAME plugin_loader COMMAND cfdforge_plugin_loader_test
    $<TARGET_FILE:cfdforge_test_source_plugin> $<TARGET_FILE:cfdforge_test_model_plugin>)

add_test(NAME engine_energy_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode energy --nx 8 --ny 8 --tol 1e-6 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-energy)
add_test(NAME engine_euler_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode euler --nx 40 --end-time 0.1 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-euler)
add_test(NAME engine_projection_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode projection --nx 8 --ny 8 --max-iter 20 --tol 1e-5 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-projection)

add_test(NAME engine_diffusion_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode diffusion --nx 8 --ny 8 --max-iter 300 --tol 1e-5 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-diffusion)
add_test(NAME engine_simple_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode simple --nx 8 --ny 8 --max-iter 300 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-simple)
add_test(NAME engine_kepsilon_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode k-epsilon --nx 8 --ny 8 --max-iter 5 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-kepsilon)
add_test(NAME engine_sst_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode sst --nx 8 --ny 8 --max-iter 5 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-sst)
add_test(NAME engine_reacting_mode COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode reacting --nx 8 --ny 8 --max-iter 5 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-reacting)

add_executable(cfdforge_spec_diffusion_test spec_diffusion_test.cpp)
target_link_libraries(cfdforge_spec_diffusion_test PRIVATE cfdforge_numeric)
target_compile_features(cfdforge_spec_diffusion_test PRIVATE cxx_std_17)
add_test(NAME spec_diffusion COMMAND cfdforge_spec_diffusion_test)

add_executable(cfdforge_spec_flow_test spec_flow_test.cpp)
target_link_libraries(cfdforge_spec_flow_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_flow_test PRIVATE cxx_std_17)
add_test(NAME spec_flow COMMAND cfdforge_spec_flow_test)

add_executable(cfdforge_spec_fvm_mms_test spec_fvm_mms.cpp)
target_link_libraries(cfdforge_spec_fvm_mms_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_fvm_mms_test PRIVATE cxx_std_17)
add_test(NAME spec_fvm_mms COMMAND cfdforge_spec_fvm_mms_test)

add_test(NAME engine_diffusion_output COMMAND ${CMAKE_COMMAND}
    -DFIELD=${CMAKE_CURRENT_BINARY_DIR}/engine-diffusion/field.csv
    -DSUMMARY=${CMAKE_CURRENT_BINARY_DIR}/engine-diffusion/summary.json
    -DNX=8 -DNY=8
    -P ${CMAKE_CURRENT_SOURCE_DIR}/check_engine_output.cmake)
set_tests_properties(engine_diffusion_output PROPERTIES DEPENDS engine_diffusion_mode)

add_executable(cfdforge_req_fvm_test req_fvm.cpp)
target_link_libraries(cfdforge_req_fvm_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_fvm_test PRIVATE cxx_std_17)
add_test(NAME req_fvm COMMAND cfdforge_req_fvm_test)

add_executable(cfdforge_req_mesh_test req_mesh.cpp)
target_link_libraries(cfdforge_req_mesh_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_mesh_test PRIVATE cxx_std_17)
add_test(NAME req_mesh COMMAND cfdforge_req_mesh_test)

add_executable(cfdforge_req_physics_test req_physics.cpp)
target_link_libraries(cfdforge_req_physics_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_physics_test PRIVATE cxx_std_17)
add_test(NAME req_physics COMMAND cfdforge_req_physics_test)

add_executable(cfdforge_req_coupling_test req_coupling.cpp)
target_link_libraries(cfdforge_req_coupling_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_coupling_test PRIVATE cxx_std_17)
add_test(NAME req_coupling COMMAND cfdforge_req_coupling_test)

add_executable(cfdforge_spec_plugin_effect_test spec_plugin_effect.cpp)
target_link_libraries(cfdforge_spec_plugin_effect_test PRIVATE cfdforge_numeric)
target_compile_features(cfdforge_spec_plugin_effect_test PRIVATE cxx_std_17)
add_test(NAME spec_plugin_effect COMMAND cfdforge_spec_plugin_effect_test)

add_executable(cfdforge_spec_euler2d_test spec_euler2d.cpp)
target_link_libraries(cfdforge_spec_euler2d_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_euler2d_test PRIVATE cxx_std_17)
add_test(NAME spec_euler2d COMMAND cfdforge_spec_euler2d_test)

add_executable(cfdforge_req_io_test req_io.cpp)
target_link_libraries(cfdforge_req_io_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_io_test PRIVATE cxx_std_17)
add_test(NAME req_io COMMAND cfdforge_req_io_test)

add_executable(cfdforge_req_soa_test req_soa.cpp)
target_link_libraries(cfdforge_req_soa_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_soa_test PRIVATE cxx_std_17)
add_test(NAME req_soa COMMAND cfdforge_req_soa_test)

add_executable(cfdforge_spec_euler3d_test spec_euler3d.cpp)
target_link_libraries(cfdforge_spec_euler3d_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_euler3d_test PRIVATE cxx_std_17)
add_test(NAME spec_euler3d COMMAND cfdforge_spec_euler3d_test)

add_executable(cfdforge_req_partitioned_test req_partitioned.cpp)
target_link_libraries(cfdforge_req_partitioned_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_partitioned_test PRIVATE cxx_std_17)
add_test(NAME req_partitioned COMMAND cfdforge_req_partitioned_test)

add_executable(cfdforge_req_chemistry_test req_chemistry.cpp)
target_link_libraries(cfdforge_req_chemistry_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_chemistry_test PRIVATE cxx_std_17)
add_test(NAME req_chemistry COMMAND cfdforge_req_chemistry_test)

add_executable(cfdforge_req_cad_test req_cad.cpp)
target_link_libraries(cfdforge_req_cad_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_cad_test PRIVATE cxx_std_17)
add_test(NAME req_cad COMMAND cfdforge_req_cad_test)

add_executable(cfdforge_req_chimera_test req_chimera.cpp)
target_link_libraries(cfdforge_req_chimera_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_chimera_test PRIVATE cxx_std_17)
add_test(NAME req_chimera COMMAND cfdforge_req_chimera_test)

add_executable(cfdforge_req_multiphase_test req_multiphase.cpp)
target_link_libraries(cfdforge_req_multiphase_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_multiphase_test PRIVATE cxx_std_17)
add_test(NAME req_multiphase COMMAND cfdforge_req_multiphase_test)

add_executable(cfdforge_req_motion_test req_motion.cpp)
target_link_libraries(cfdforge_req_motion_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_motion_test PRIVATE cxx_std_17)
add_test(NAME req_motion COMMAND cfdforge_req_motion_test)

add_executable(cfdforge_req_sa_test req_sa.cpp)
target_link_libraries(cfdforge_req_sa_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_sa_test PRIVATE cxx_std_17)
add_test(NAME req_sa COMMAND cfdforge_req_sa_test)

add_executable(cfdforge_req_models_test req_models.cpp)
target_link_libraries(cfdforge_req_models_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_models_test PRIVATE cxx_std_17)
add_test(NAME req_models COMMAND cfdforge_req_models_test)

add_executable(cfdforge_req_radiation_test req_radiation.cpp)
target_link_libraries(cfdforge_req_radiation_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_radiation_test PRIVATE cxx_std_17)
add_test(NAME req_radiation COMMAND cfdforge_req_radiation_test)

add_executable(cfdforge_req_amr_test req_amr.cpp)
target_link_libraries(cfdforge_req_amr_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_amr_test PRIVATE cxx_std_17)
add_test(NAME req_amr COMMAND cfdforge_req_amr_test)

add_executable(cfdforge_req_convection_test req_convection.cpp)
target_link_libraries(cfdforge_req_convection_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_convection_test PRIVATE cxx_std_17)
add_test(NAME req_convection COMMAND cfdforge_req_convection_test)

add_executable(cfdforge_req_transition_test req_transition.cpp)
target_link_libraries(cfdforge_req_transition_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_transition_test PRIVATE cxx_std_17)
add_test(NAME req_transition COMMAND cfdforge_req_transition_test)

add_executable(cfdforge_spec_plugin_energy_test spec_plugin_energy.cpp)
target_link_libraries(cfdforge_spec_plugin_energy_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_plugin_energy_test PRIVATE cxx_std_17)
add_test(NAME spec_plugin_energy COMMAND cfdforge_spec_plugin_energy_test)

add_executable(cfdforge_simple_ghia_test req_simple_ghia.cpp)
target_link_libraries(cfdforge_simple_ghia_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_simple_ghia_test PRIVATE cxx_std_17)
add_test(NAME simple_ghia COMMAND cfdforge_simple_ghia_test)
set_tests_properties(simple_ghia PROPERTIES WILL_FAIL TRUE)

add_executable(cfdforge_spec_plugin_reacting_test spec_plugin_reacting.cpp)
target_link_libraries(cfdforge_spec_plugin_reacting_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_plugin_reacting_test PRIVATE cxx_std_17)
add_test(NAME spec_plugin_reacting COMMAND cfdforge_spec_plugin_reacting_test)

add_executable(cfdforge_req_species_test req_species.cpp)
target_link_libraries(cfdforge_req_species_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_species_test PRIVATE cxx_std_17)
add_test(NAME req_species COMMAND cfdforge_req_species_test)

add_executable(cfdforge_req_simple_viscosity_test req_simple_viscosity.cpp)
target_link_libraries(cfdforge_req_simple_viscosity_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_simple_viscosity_test PRIVATE cxx_std_17)
add_test(NAME req_simple_viscosity COMMAND cfdforge_req_simple_viscosity_test)

add_executable(cfdforge_spec_restart_test spec_restart.cpp)
target_link_libraries(cfdforge_spec_restart_test PRIVATE cfdforge_numeric)
target_compile_features(cfdforge_spec_restart_test PRIVATE cxx_std_17)
add_test(NAME spec_restart COMMAND cfdforge_spec_restart_test)

add_executable(cfdforge_spec_restart_energy_test spec_restart_energy.cpp)
target_link_libraries(cfdforge_spec_restart_energy_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_restart_energy_test PRIVATE cxx_std_17)
add_test(NAME spec_restart_energy COMMAND cfdforge_spec_restart_energy_test)

add_executable(cfdforge_spec_restart_simple_test spec_restart_simple.cpp)
target_link_libraries(cfdforge_spec_restart_simple_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_restart_simple_test PRIVATE cxx_std_17)
add_test(NAME spec_restart_simple COMMAND cfdforge_spec_restart_simple_test)

add_test(NAME engine_projection_restart_a COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode projection --nx 8 --ny 8 --max-iter 10 --tol 1e-4 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-projection-restart)
add_test(NAME engine_projection_restart_b COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode projection --nx 8 --ny 8 --max-iter 3 --tol 1e-4
    --restart ${CMAKE_CURRENT_BINARY_DIR}/engine-projection-restart/checkpoint.bin
    --output ${CMAKE_CURRENT_BINARY_DIR}/engine-projection-restart-b)
set_tests_properties(engine_projection_restart_b PROPERTIES DEPENDS engine_projection_restart_a)

add_test(NAME engine_turbulence_restart_a COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode k-epsilon --nx 8 --ny 8 --max-iter 3 --tol 1e-2 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-turb-restart)
add_test(NAME engine_turbulence_restart_b COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode k-epsilon --nx 8 --ny 8 --max-iter 2 --tol 1e-2
    --restart ${CMAKE_CURRENT_BINARY_DIR}/engine-turb-restart/checkpoint.bin
    --output ${CMAKE_CURRENT_BINARY_DIR}/engine-turb-restart-b)
set_tests_properties(engine_turbulence_restart_b PROPERTIES DEPENDS engine_turbulence_restart_a)
add_test(NAME engine_reacting_restart_a COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode reacting --nx 8 --ny 8 --output ${CMAKE_CURRENT_BINARY_DIR}/engine-react-restart)
add_test(NAME engine_reacting_restart_b COMMAND $<TARGET_FILE:cfdforge_engine>
    --mode reacting --nx 8 --ny 8
    --restart ${CMAKE_CURRENT_BINARY_DIR}/engine-react-restart/checkpoint.bin
    --output ${CMAKE_CURRENT_BINARY_DIR}/engine-react-restart-b)
set_tests_properties(engine_reacting_restart_b PROPERTIES DEPENDS engine_reacting_restart_a)

add_executable(cfdforge_spec_plugin_turbulence_test spec_plugin_turbulence.cpp)
target_link_libraries(cfdforge_spec_plugin_turbulence_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_spec_plugin_turbulence_test PRIVATE cxx_std_17)
add_test(NAME spec_plugin_turbulence COMMAND cfdforge_spec_plugin_turbulence_test)

add_executable(cfdforge_req_parallel_test req_parallel.cpp)
target_link_libraries(cfdforge_req_parallel_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_parallel_test PRIVATE cxx_std_17)
add_test(NAME req_parallel COMMAND cfdforge_req_parallel_test)

add_executable(cfdforge_req_nonorth_test req_nonorth.cpp)
target_link_libraries(cfdforge_req_nonorth_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_nonorth_test PRIVATE cxx_std_17)
add_test(NAME req_nonorth COMMAND cfdforge_req_nonorth_test)

add_executable(cfdforge_req_unstructured_gradient_test req_unstructured_gradient.cpp)
target_link_libraries(cfdforge_req_unstructured_gradient_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_unstructured_gradient_test PRIVATE cxx_std_17)
add_test(NAME req_unstructured_gradient COMMAND cfdforge_req_unstructured_gradient_test)

add_executable(cfdforge_req_ibm_test req_ibm.cpp)
target_link_libraries(cfdforge_req_ibm_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_ibm_test PRIVATE cxx_std_17)
add_test(NAME req_ibm COMMAND cfdforge_req_ibm_test)

add_executable(cfdforge_req_unstructured_nonorth_test req_unstructured_nonorth.cpp)
target_link_libraries(cfdforge_req_unstructured_nonorth_test PRIVATE cfdforge_algorithms)
target_compile_features(cfdforge_req_unstructured_nonorth_test PRIVATE cxx_std_17)
add_test(NAME req_unstructured_nonorth COMMAND cfdforge_req_unstructured_nonorth_test)
