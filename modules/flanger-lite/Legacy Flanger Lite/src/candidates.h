#pragma once
#include "fingerprint.h"
struct Candidate {const char* name; size_t size; std::array<uint32_t,8> hash;};
