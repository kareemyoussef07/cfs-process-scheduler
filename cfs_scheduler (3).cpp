#include "cfs_scheduler.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string>
#include "rb_tree.h"
using namespace std;

Metrics runCFS(vector<Process>& ps, bool verbose, double latency, int minGran) {
    sort(ps.begin(), ps.end(), [](auto& a, auto& b) { return a.arrival < b.arrival; });
    RBTree tree;
    int n = ps.size(), next = 0, done = 0, time = 0, cs = 0, lastPid = -1;
    long long totalWeight = 0;
    double minVruntime = 0;
    string gantt;

    while (done < n) {
        while (next < n && ps[next].arrival <= time) {
            Process& p = ps[next++];
            p.vruntime = max(p.vruntime, minVruntime);
            tree.insert(&p);
            totalWeight += p.weight;
            if (verbose) cout << "[t=" << time << "] " << p.name << " arrives (vr=" << p.vruntime << ")\n";
        }
        if (tree.empty()) {
            time = ps[next].arrival;
            continue;
        }
        Process* cur = tree.extractMin();
        minVruntime = max(minVruntime, cur->vruntime);
        if (cur->firstRun < 0) cur->firstRun = time;
        if (lastPid != cur->pid) { cs++; lastPid = cur->pid; }

        int slice = max(minGran, (int)(latency * cur->weight / totalWeight));
        int run = min(slice, cur->remaining);
        if (verbose)
            cout << "[t=" << setw(3) << time << "] run " << cur->name << " for " << run << "ms (slice=" << slice
                 << ", vr " << fixed << setprecision(1) << cur->vruntime << " -> "
                 << cur->vruntime + run * (double)NICE0 / cur->weight << ")\n";
        gantt += "|" + cur->name + ":" + to_string(time) + "-" + to_string(time + run);
        time += run;
        cur->remaining -= run;
        cur->vruntime += run * (double)NICE0 / cur->weight;

        if (cur->remaining > 0) tree.insert(cur);
        else {
            cur->finish = time;
            totalWeight -= cur->weight;
            done++;
            if (verbose) cout << "        " << cur->name << " finished at t=" << time << "\n";
        }
    }
    if (verbose) cout << "\nGantt: " << gantt << "|\n";
    return computeMetrics(ps, cs);
}
