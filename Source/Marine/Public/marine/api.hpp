#pragma once

// Unreal builds this folder as a module and sets MARINE_API to DLLEXPORT or
// DLLIMPORT, which are macros from its platform header. The standalone tests
// have neither, so MARINE_API becomes empty.
#ifdef MARINE_API
#include "HAL/Platform.h"
#else
#define MARINE_API
#endif
