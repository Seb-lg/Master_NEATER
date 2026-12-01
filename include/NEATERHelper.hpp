//
// Created by seb on 17/07/2020.
//

#pragma once

#include <src/NEATER/MutationTypes.hpp>
#include <list>

/// inline (C++17): defined once for the whole program, so the library and the tests link without Main.cpp
inline std::list<MutationType> globalMutations;
inline int lastGeneration = 0;

#define USE_PREVMUTATION 0.7f
#define NB_MUT_USE 1500
#define THRESHOLD_HISTO 1.0f

#define NB_MUTLOOP 10