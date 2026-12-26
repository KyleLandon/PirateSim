#pragma once

// Axis and sign contract. Every number that crosses into Unreal relies on it.
//
// Axes (body frame, same as Unreal):
//   +X bow, +Y starboard, +Z up.  cross(+X, +Y) = +Z.
//
// READ THIS BEFORE TOUCHING ROTATION. Unreal has two opposite conventions:
//
//   FRotator angles            Rotation vectors (torque, angular velocity, FQuat)
//   +Pitch  bow up             +Y  bow DOWN
//   +Roll   starboard rail down  +X  starboard rail UP
//   +Yaw    bow to starboard   +Z  bow to starboard   (only yaw agrees)
//
// All simulation state uses rotation vectors. Use pitch_rad(), heel_rad() and
// heading_rad() to read human-friendly angles. Tests lock both conventions.
//
// Controls:
//   helm  -1..+1, +1 turns the bow to starboard when moving ahead.
//   sheet  0..1,  0 is hauled tight, 1 is fully eased.
//
// Wind: "from" is where the air comes from. Heading 0 points to +X and grows
// toward +Y.

namespace marine {
}
