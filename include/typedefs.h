#pragma once

#ifndef __cpp_lib_concepts
#define __cpp_lib_concepts
#endif

#include <span>
#include <concepts>

using std::span;

// A single byte
typedef unsigned char byte;
static_assert(sizeof(byte) == 1);

// Meant to represent 2 bytes
typedef unsigned short halfword;
static_assert(sizeof(halfword) == 2);

// 64-bit unsigned integer
typedef unsigned long long uint64;
static_assert(sizeof(uint64) == 8);

template<typename T>
concept Tickable = requires(T a, uint64 cycle) {
    { a.Tick(cycle) } -> std::same_as<uint64>;
};

// Small macro to make the program fail fast
// Used when implementation is yet to be done.
#ifdef _MSC_VER
#include <assert.h>
#define CRASH_NOW() assert(false);
#else
#define CRASH_NOW() __builtin_trap();
#endif

// Compile-time constant for checking debug builds
constexpr bool IS_DEBUG
#ifdef NDEBUG
    = false;
#else
    = true;
#endif