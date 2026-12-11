#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
#include <cstdio>
using namespace std;

// one process from the input
struct Process {
    char name;
    int arrival;
    int service;   // service time (or priority for aging)
};

int lastTime, n;
vector<Process> procs;
vector<vector<char>> timeline;   // timeline[time][process]
vector<int> finish;              // finish time of each process

// clear the timeline before running a new policy
void reset() {
    timeline.assign(lastTime, vector<char>(n, ' '));
    finish.assign(n, lastTime);
}

// mark '.' for every moment a process was waiting
void fillWaiting() {
    for (int i = 0; i < n; i++)
        for (int t = procs[i].arrival; t < finish[i] && t < lastTime; t++)
            if (timeline[t][i] != '*')
                timeline[t][i] = '.';
}

// add every process that arrives at time t to the queue
void addArrivals(queue<int>& q, int t) {
    for (int i = 0; i < n; i++)
        if (procs[i].arrival == t)
            q.push(i);
}

// 1: First Come First Serve
void fcfs() {
    int t = 0;
    for (int i = 0; i < n; i++) {
        t = max(t, procs[i].arrival);
        for (int k = 0; k < procs[i].service; k++, t++)
            if (t < lastTime) timeline[t][i] = '*';
        finish[i] = t;
    }
}

// 2: Round Robin with quantum q
void rr(int quantum) {
    queue<int> q;
    vector<int> left(n);
    for (int i = 0; i < n; i++) left[i] = procs[i].service;
    addArrivals(q, 0);
    int used = 0;
    for (int t = 0; t < lastTime; t++) {
        int p = -1;
        if (!q.empty()) {
            p = q.front();
            timeline[t][p] = '*';
            left[p]--;
            used++;
        }
        addArrivals(q, t + 1);   // new arrivals go before the preempted process
        if (p == -1) continue;
        if (left[p] == 0) {
            finish[p] = t + 1;
            q.pop();
            used = 0;
        } else if (used == quantum) {
            q.pop();
            q.push(p);
            used = 0;
        }
    }
}

// 3: Shortest Process Next and 5: Highest Response Ratio Next (both non-preemptive)
void nonPreemptive(bool hrrn) {
    vector<bool> done(n, false);
    int t = 0;
    for (int count = 0; count < n; count++) {
        int best = -1;
        double bestValue = 0;
        for (int i = 0; i < n; i++) {
            if (done[i] || procs[i].arrival > t) continue;
            double value;
            if (hrrn) value = (double)(t - procs[i].arrival + procs[i].service) / procs[i].service;
            else value = -procs[i].service;   // smaller service is better
            if (best == -1 || value > bestValue) {
                best = i;
                bestValue = value;
            }
        }
        if (best == -1) {   // CPU is idle, jump to the next arrival
            for (int i = 0; i < n; i++)
                if (!done[i]) { t = procs[i].arrival; break; }
            count--;
            continue;
        }
        for (int k = 0; k < procs[best].service; k++, t++)
            if (t < lastTime) timeline[t][best] = '*';
        finish[best] = t;
        done[best] = true;
    }
}

// 4: Shortest Remaining Time (preemptive)
void srt() {
    vector<int> left(n);
    for (int i = 0; i < n; i++) left[i] = procs[i].service;
    for (int t = 0; t < lastTime; t++) {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (procs[i].arrival <= t && left[i] > 0 && (best == -1 || left[i] < left[best]))
                best = i;
        if (best == -1) continue;
        timeline[t][best] = '*';
        left[best]--;
        if (left[best] == 0) finish[best] = t + 1;
    }
}

// 6 and 7: Feedback, quantum is 1 for FB-1 and 2^level for FB-2i
void feedback(bool powerOfTwo) {
    vector<queue<int>> levels(n + 1);
    vector<int> left(n), level(n, 0);
    for (int i = 0; i < n; i++) left[i] = procs[i].service;
    auto anyReady = [&]() {
        for (auto& lq : levels) if (!lq.empty()) return true;
        return false;
    };
    for (int i = 0; i < n; i++)
        if (procs[i].arrival == 0) levels[0].push(i);
    int t = 0;
    while (t < lastTime) {
        int p = -1;
        for (auto& lq : levels)
            if (!lq.empty()) { p = lq.front(); lq.pop(); break; }
        if (p == -1) {   // nothing ready
            t++;
            for (int i = 0; i < n; i++)
                if (procs[i].arrival == t) levels[0].push(i);
            continue;
        }
        int quantum = powerOfTwo ? (1 << level[p]) : 1;
        for (int k = 0; k < quantum && left[p] > 0 && t