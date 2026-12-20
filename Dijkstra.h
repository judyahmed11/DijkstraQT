#pragma once
#include <iostream>
#include <algorithm>
#include <climits>
#include "Graph.h"
#include "PriorityQueue.h"
using namespace std;

struct Step {
    bool isVisit;      // true = vertex u was finalised, false = edge u->v was relaxed
    int u, v;
    long long dist;
};

struct Result {
    vector<Step> steps;
    vector<long long> dist;   // LLONG_MAX = unreachable
    vector<int> parent;       // previous vertex on the shortest path
    vector<int> order;        // order in which vertices were finalised

    std::vector<int> pathTo(int target) const {
        std::vector<int> path;
        if (dist[target] == LLONG_MAX) return path;
        for (int v = target; v != -1; v = parent[v]) path.push_back(v);
        reverse(path.begin(), path.end());
        return path;
    }
};

inline Result dijkstra(const Graph& g, int source) {
    Result r;
    r.dist.assign(g.size(), LLONG_MAX);
    r.parent.assign(g.size(), -1);
    vector<bool> done(g.size(), false);
    PriorityQueue pq;
    r.dist[source] = 0;
    pq.push(source, 0);

    int u;
    long long d;
    while (pq.pop(u, d)) {
        if (done[u]) continue;     // skip outdated queue entries
        done[u] = true;
        r.order.push_back(u);
        r.steps.push_back({ true, u, -1, d });
        for (const EdgeNode* e = g.edges(u); e; e = e->next) {
            long long candidate = d + e->weight;
            if (candidate < r.dist[e->to]) {   // relaxation
                r.dist[e->to] = candidate;
                r.parent[e->to] = u;
                pq.push(e->to, candidate);
                r.steps.push_back({ false, u, e->to, candidate });
            }
        }
    }
    return r;
}