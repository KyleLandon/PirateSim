#pragma once

#include "marine/vec3.hpp"

namespace marine {

// Single conversion boundary between SI marine quantities and Unreal units.
// Axes already match Unreal, so these functions change units only.

Vec3 position_m_to_uu(const Vec3& position_m);
Vec3 position_uu_to_m(const Vec3& position_uu);

Vec3 velocity_mps_to_uu(const Vec3& velocity_mps);
Vec3 velocity_uu_to_mps(const Vec3& velocity_uu);

Vec3 force_n_to_uu(const Vec3& force_n);
Vec3 force_uu_to_n(const Vec3& force_uu);

Vec3 torque_nm_to_uu(const Vec3& torque_nm);
Vec3 torque_uu_to_nm(const Vec3& torque_uu);

double length_m_to_uu(double metres);
double length_uu_to_m(double unreal_units);

}  // namespace marine
