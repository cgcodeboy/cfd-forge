#include <cmath>
#include <filesystem>
#include <vector>

#include "algorithms/coupling/fsi.hpp"
#include "algorithms/io/checkpoint.hpp"
#include "algorithms/mesh/quality.hpp"
#include "algorithms/multiphase/euler_euler.hpp"
#include "algorithms/fvm/non_orthogonal.hpp"
#include "algorithms/mesh/amr.hpp"
#include "algorithms/mesh/motion.hpp"
#include "algorithms/mesh/overset.hpp"
#include "algorithms/parallel/partition.hpp"
#include "algorithms/verification/vv.hpp"

using namespace cfdforge::algorithms;

int main() {
    const auto partition = block_partition(10, 3);
    if (partition.begin[0] != 0 || partition.end[2] != 10) return 1;
    const auto weights = greedy_partition({1.0, 2.0, 3.0, 4.0}, 2);
    if (weights.size() != 4) return 2;
    if (std::abs(global_sum({1.0, 2.0, 3.0}) - 6.0) > 1e-12) return 3;

    const StructuredMesh2D mesh(10, 5);
    const auto quality = structured_quality(mesh);
    if (quality.aspect_ratio <= 0.0) return 4;
    const auto halo = exchange_halo_1d({1.0, 2.0, 3.0});
    if (halo.left != 1.0 || halo.right != 3.0) return 20;
    const auto marked = mark_refinement({0.1, 0.5, 1.0}, 0.4);
    if (marked.size() != 2) return 21;
    const FaceGeometry orthogonal{1.0, 1.0, 0.0, 0.1};
    if (std::abs(non_orthogonal_diffusive_flux(1.0, orthogonal, 0.0, 1.0, 10.0, 0.0) - 10.0) > 1e-12) return 23;
    const auto restricted = restrict_average({1.0, 1.0, 1.0, 1.0}, 2, 2, 1, 1);
    if (restricted.size() != 1 || std::abs(restricted[0] - 1.0) > 1e-12) return 26;
    const auto sixdof = integrate_six_dof({}, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.1);
    if (std::abs(sixdof.x - 0.01) > 1e-12 || std::abs(sixdof.yaw - 0.01) > 1e-12) return 27;
    if (immersed_boundary_force(0.0, 1.0, 2.0, 0.1) <= 0.0) return 28;

    const auto fine = bilinear_prolongate({0.0, 0.0, 0.0, 0.0}, 2, 2, 3, 3);
    if (fine.size() != 9 || std::abs(fine[4]) > 1e-12) return 24;
    const auto overset_value = overset_interpolate(mesh, std::vector<double>(static_cast<std::size_t>(mesh.cell_count()), 2.0),
                                                    std::vector<double>(static_cast<std::size_t>(mesh.cell_count()), 1.0), 0.05, 0.05);
    if (std::abs(overset_value - 2.0) > 1e-12) return 25;

    const auto donor = nearest_donor(mesh, std::vector<double>(static_cast<std::size_t>(mesh.cell_count()), 1.0), 0.05, 0.05);
    if (donor.index < 0) return 22;

    const auto body = advance_rigid_body({0.0, 0.0, 0.0, 1.0, 0.0, 0.0}, 0.5);
    if (std::abs(body.x - 0.5) > 1e-12) return 5;

    const std::string path = (std::filesystem::temp_directory_path() / "cfdforge-checkpoint.bin").string();
    if (!write_checkpoint(path, {{"temperature", 2, 2, {1.0, 2.0, 3.0, 4.0}}})) return 6;
    std::vector<FieldSnapshot> loaded;
    if (!read_checkpoint(path, loaded)) return 7;
    if (loaded.size() != 1 || loaded[0].name != "temperature" || loaded[0].values[3] != 4.0) return 8;
    std::filesystem::remove(path);

    const auto study = convergence_study(0.1, 0.025, 0.00625, 2.0);
    if (study.observed_order < 1.5 || study.observed_order > 2.5) return 9;
    if (std::abs(mms_diffusion_source(0.5, 1.0) - 3.14159265358979323846 * 3.14159265358979323846) > 1e-9) return 10;

    const TwoFluidState two_fluid{0.1, 1.0, 0.0, 1000.0, 1.0, 1e-4};
    if (euler_euler_mixture_density(two_fluid) <= 0.0) return 11;
    if (two_fluid_drag_source(two_fluid, 1e-3) <= 0.0) return 12;

    const auto updated = spring_mass_step({0.0, 0.0, 1.0, 1.0, 0.0}, 1.0, 0.01);
    if (updated.displacement <= 0.0) return 13;
    if (added_mass_force(2.0, 3.0) != 6.0) return 14;
    return 0;
}
