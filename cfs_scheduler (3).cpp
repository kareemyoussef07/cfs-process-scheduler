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

    //janahassan
}
struct Node {
    Process* p;
    Node* l, * r, * par;
    bool red;
};

class RBTree {
public:
    Node* NIL;       // sentinel (always black)
    Node* root;
    Node* leftmost;  // cached minimum -> O(1) getMin
    int sz = 0;

    RBTree() {
        NIL = new Node{ nullptr, nullptr, nullptr, nullptr, false };
        NIL->l = NIL->r = NIL->par = NIL;
        root = leftmost = NIL;
    }
    ~RBTree() { destroy(root); delete NIL; }

    // order by vruntime, tie-break by pid
    static bool less(const Process* a, const Process* b) {
        if (a->vruntime != b->vruntime) return a->vruntime < b->vruntime;
        return a->pid < b->pid;
    }

    bool empty() const { return sz == 0; }
    Process* getMin() const { return leftmost == NIL ? nullptr : leftmost->p; }

    Node* insert(Process* p) {
        Node* z = new Node{ p, NIL, NIL, NIL, true };
        Node* y = NIL, * x = root;
        while (x != NIL) {
            y = x;
            x = less(p, x->p) ? x->l : x->r;
        }
        z->par = y;
        if (y == NIL) root = z;
        else if (less(p, y->p)) y->l = z;
        else y->r = z;
        if (leftmost == NIL || less(p, leftmost->p)) leftmost = z;
        insertFixup(z);
        sz++;
        return z;
    }
void rotateLeft(Node* x) {
    Node* y = x->r;
    x->r = y->l;
    if (y->l != NIL) y->l->par = x;
    y->par = x->par;
    if (x->par == NIL) root = y;
    else if (x == x->par->l) x->par->l = y;
    else x->par->r = y;
    y->l = x;
    x->par = y;
}
void rotateRight(Node* x) {
    Node* y = x->l;
    x->l = y->r;
    if (y->r != NIL) y->r->par = x;
    y->par = x->par;
    if (x->par == NIL) root = y;
    else if (x == x->par->r) x->par->r = y;
    else x->par->l = y;
    y->r = x;
    x->par = y;
}
void insertFixup(Node* z) {
    while (z->par->red) {
        if (z->par == z->par->par->l) {
            Node* y = z->par->par->r;  // uncle
            if (y->red) {
                z->par->red = false;
                y->red = false;
                z->par->par->red = true;
                z = z->par->par;
            }
            else {
                if (z == z->par->r) { z = z->par; rotateLeft(z); }
                z->par->red = false;
                z->par->par->red = true;
                rotateRight(z->par->par);
            }
        }
        else {
            Node* y = z->par->par->l;
            if (y->red) {
                z->par->red = false;
                y->red = false;
                z->par->par->red = true;
                z = z->par->par;
            }
            else {
                if (z == z->par->l) { z = z->par; rotateRight(z); }
                z->par->red = false;
                z->par->par->red = true;
                rotateLeft(z->par->par);
            }
        }
    }
    root->red = false;
}
