#pragma once

// Min-priority queue built on a sorted linked list
class PriorityQueue {
    struct Node {
        int vertex;
        long long dist;
        Node* next;
    };
    Node* head = nullptr;

public:
    PriorityQueue() {}
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;
    ~PriorityQueue() { int v; long long d; while (pop(v, d)) {} }

    // O(n): walk to the correct sorted position
    void push(int vertex, long long dist) {
        Node** link = &head;
        while (*link && (*link)->dist <= dist) link = &(*link)->next;
        *link = new Node{ vertex, dist, *link };
    }

    // O(1): the smallest distance is always at the head
    bool pop(int& vertex, long long& dist) {
        if (!head) return false;
        Node* first = head;
        vertex = first->vertex;
        dist = first->dist;
        head = first->next;
        delete first;
        return true;
    }
};
