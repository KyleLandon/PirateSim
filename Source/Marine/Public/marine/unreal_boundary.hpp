#pragma once

#include "marine/api.hpp"
#include "marine/vec3.hpp"

namespace marine {

// Single conversion boundary between SI marine quantities and Unreal units.
// Axes already match Unreal, so these functions change units only.

MARINE_API Vec3 position_m_to_uu(const Vec3& position_m);
MARINE_API Vec3 position_uu_to_m(const Vec3& position_uu);

MARINE_API Vec3 velocity_mps_to_uu(const Vec3& velocity_mps);
MARINE_API Vec3 velocity_uu_to_mps(const Vec3& velocity_uu);

MARINE_API Vec3 force_n_to_uu(const Vec3& force_n);
MARINE_API Vec3 force_uu_to_n(const Vec3& force_uu);

MARINE_API Vec3 torque_nm_to_uu(const Vec3& torque_nm);
MARINE_API Vec3 torque_uu_to_nm(const Vec3& torque_uu);

MARINE_API double length_m_to_uu(double metres);
MARINE_API double length_uu_to_m(double unreal_units);

}  // namespace marine
