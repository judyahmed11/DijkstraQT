#pragma once
#include <string>
#include <vector>
using namespace std;

// One node of an adjacency linked list
struct EdgeNode {
    int to;
    int weight;
    EdgeNode* next;
};

// Graph stored as an array of linked lists
class Graph {
public:
    Graph() {}
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    ~Graph() { clear(); }

    int size() const { return (int)names.size(); }
    const std::string& name(int v) const { return names[v]; }
    const EdgeNode* edges(int v) const { return heads[v]; }

    // returns the index of a vertex, creating it if needed
    int vertex(const std::string& n) {
        for (int i = 0; i < size(); ++i)
            if (names[i] == n) return i;
        names.push_back(n);
        heads.push_back(nullptr);
        return size() - 1;
    }

    // undirected edge; an existing edge gets the new weight
    void addEdge(int a, int b, int w) {
        insert(a, b, w);
        insert(b, a, w);
    }

    void removeEdge(int a, int b) {
        erase(a, b);
        erase(b, a);
    }

    void clear() {
        for (EdgeNode* p : heads)
            while (p) { EdgeNode* n = p->next; delete p; p = n; }
        heads.clear();
        names.clear();
    }

private:
    vector<std::string> names;
    vector<EdgeNode*> heads;

    void insert(int from, int to, int w) {
        for (EdgeNode* p = heads[from]; p; p = p->next)
            if (p->to == to) { p->weight = w; return; }
        heads[from] = new EdgeNode{to, w, heads[from]};
    }

    void erase(int from, int to) {
        for (EdgeNode** link = &heads[from]; *link; link = &(*link)->next)
            if ((*link)->to == to) {
                EdgeNode* dead = *link;
                *link = dead->next;
                delete dead;
                return;
            }
    }
};
