//
// Copyright (c) 2025 Kristian Ivarsson
//
// Licensed under the MIT License. See https://opensource.org/licenses/MIT for details.
//

#pragma once

#include <version>

#define POLY_VERSION_MAJOR 6
#define POLY_VERSION_MINOR 0
#define POLY_VERSION_PATCH 0

#define POLY_PASTE( major, minor, patch) v##major##_##minor##_##patch
#define POLY_SPACE( major, minor, patch) POLY_PASTE( major, minor, patch)

#if defined( __STDCPP_FLOAT64_T__) && defined( __cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
   #define poly_version poly::inline POLY_SPACE( POLY_VERSION_MAJOR, POLY_VERSION_MINOR, POLY_VERSION_PATCH)
#else
   #if defined( __STDCPP_FLOAT64_T__)
      #define POLY_ABI_FLOAT f64
   #else
      #define POLY_ABI_FLOAT dbl
   #endif

   #if defined( __cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
      #define POLY_ABI_CHRONO tzd
   #else
      #define POLY_ABI_CHRONO utc
   #endif

   #define POLY_ABI_PASTE( flt, chr) abi_##flt##_##chr
   #define POLY_ABI_SPACE( flt, chr) POLY_ABI_PASTE( flt, chr)

   #define poly_version poly::inline POLY_SPACE( POLY_VERSION_MAJOR, POLY_VERSION_MINOR, POLY_VERSION_PATCH)::inline POLY_ABI_SPACE( POLY_ABI_FLOAT, POLY_ABI_CHRONO)
#endif

namespace poly_version
{
   namespace core::inline tale
   {
      constexpr struct
      {
         int major = POLY_VERSION_MAJOR;
         int minor = POLY_VERSION_MINOR;
         int patch = POLY_VERSION_PATCH;
         int whole = major * 10000 + minor * 100 + patch;
      } version{};
   } // core::tale
} // poly_version
