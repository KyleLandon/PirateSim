#pragma once

// Axis and sign contract for Pirate Simulator.
//
// Library and Unreal share the same axis directions:
//   +X = bow / forward
//   +Y = starboard / right
//   +Z = up
// The triad is left-handed, matching Unreal. Cross products in this library
// use marine::cross_unreal so +X cross +Y = +Z.
//
// Rotation signs (Unreal-compatible):
//   +yaw   about +Z turns the bow toward starboard (+Y)
//   +pitch about +Y raises the bow
//   +roll  about +X lowers the starboard rail (heel to starboard)
//
// Helm:
//   With forward way, moving the tiller to port turns the bow to starboard.
//   Tiller angle is positive to starboard.
//
// Wind:
//   Meteorological "from" is the direction the air comes from.
//   True-wind velocity is the direction the air is moving toward.
//   A northerly wind (from north) has velocity toward south.
//   In this project a world heading of 0 rad means from/toward +X.
//   Heading increases toward +Y (starboard of +X), left-handed.
//
// Speed:
//   Library speeds are metres per second. Knots appear only at UI and
//   design-input boundaries. 1 knot = 1852/3600 m/s.
//
// Angles:
//   Library angles are radians. Degrees appear only at UI and authoring
//   boundaries.

namespace marine {
// Intentionally empty: this header is the written axis contract.
}
