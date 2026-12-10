#pragma once
#include "Types.h"

size_t buildJson(char* out, size_t cap, const Telemetry& t);
bool sameCore(const Telemetry& a, const Telemetry& b);
