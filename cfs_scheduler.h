#pragma once
#include <vector>
#include "metrics.h"
#include "process.h"

Metrics runCFS(std::vector<Process>& ps, bool verbose, double latency = 20, int minGran = 4);
