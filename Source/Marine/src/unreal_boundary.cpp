#include "marine/unreal_boundary.hpp"

#include "marine/units.hpp"

namespace marine {

Vec3 position_m_to_uu(const Vec3& position_m) { return position_m * kMetresToUnreal; }
Vec3 position_uu_to_m(const Vec3& position_uu) { return position_uu * kUnrealToMetres; }

Vec3 velocity_mps_to_uu(const Vec3& velocity_mps) { return velocity_mps * kMetresToUnreal; }
Vec3 velocity_uu_to_mps(const Vec3& velocity_uu) { return velocity_uu * kUnrealToMetres; }

Vec3 force_n_to_uu(const Vec3& force_n) { return force_n * kNewtonsToUnrealForce; }
Vec3 force_uu_to_n(const Vec3& force_uu) { return force_uu * kUnrealForceToNewtons; }

Vec3 torque_nm_to_uu(const Vec3& torque_nm) { return torque_nm * kNewtonMetresToUnrealTorque; }
Vec3 torque_uu_to_nm(const Vec3& torque_uu) { return torque_uu * kUnrealTorqueToNewtonMetres; }

double length_m_to_uu(double metres) { return metres * kMetresToUnreal; }
double length_uu_to_m(double unreal_units) { return unreal_units * kUnrealToMetres; }

}  // namespace marine
