#pragma once

#include "marine/vec3.hpp"

#include <cmath>

namespace marine {

// Component layout and algebra match Unreal's FQuat, so values copy across
// unchanged. Rotates body-frame vectors into the world frame.
struct Quat {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double w = 1.0;
};

inline Quat normalized(const Quat& q) {
  const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (len <= 0.0) {
    return {};
  }
  return {q.x / len, q.y / len, q.z / len, q.w / len};
}

inline Quat from_yaw(double yaw_rad) {
  return {0.0, 0.0, std::sin(0.5 * yaw_rad), std::cos(0.5 * yaw_rad)};
}

inline Vec3 rotate(const Quat& q, const Vec3& v) {
  const Vec3 u{q.x, q.y, q.z};
  const Vec3 t = cross_unreal(u, v) * 2.0;
  return v + t * q.w + cross_unreal(u, t);
}

inline Vec3 unrotate(const Quat& q, const Vec3& v) {
  return rotate(Quat{-q.x, -q.y, -q.z, q.w}, v);
}

// Advance by a world-frame rotation vector rate.
inline Quat integrate(const Quat& q, const Vec3& omega_world, double dt) {
  const Vec3 h = omega_world * (0.5 * dt);
  return normalized(Quat{
      q.x + h.x * q.w + h.y * q.z - h.z * q.y,
      q.y - h.x * q.z + h.y * q.w + h.z * q.x,
      q.z + h.x * q.y - h.y * q.x + h.z * q.w,
      q.w - h.x * q.x - h.y * q.y - h.z * q.z,
  });
}

}  // namespace marine
