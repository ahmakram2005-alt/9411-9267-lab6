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
        for (int k = 0; k < quantum && left[p] > 0 && t < lastTime; k++) {
            timeline[t][p] = '*';
            left[p]--;
            t++;
            for (int i = 0; i < n; i++)
                if (procs[i].arrival == t) levels[0].push(i);
        }
        if (left[p] == 0) {
            finish[p] = t;
        } else {
            if (anyReady() && level[p] < n) level[p]++;   // move down only if someone else is waiting
            levels[level[p]].push(p);
        }
    }
}

// 8: Aging (Xinu style), the input number is the priority
void aging(int quantum) {
    vector<int> priority(n), waiting(n, 0);
    vector<bool> ready(n, false);
    int current = -1;
    for (int t = 0; t < lastTime; t += quantum) {
        for (int i = 0; i < n; i++)
            if (procs[i].arrival <= t && !ready[i]) {
                ready[i] = true;
                priority[i] = procs[i].service;
            }
        for (int i = 0; i < n; i++) {
            if (!ready[i]) continue;
            if (i == current) {
                priority[i] = procs[i].service;   // back to its initial priority
                waiting[i] = 0;
            } else {
                priority[i]++;
                waiting[i]++;
            }
        }
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (!ready[i]) continue;
            if (best == -1 || priority[i] > priority[best] ||
                (priority[i] == priority[best] && waiting[i] > waiting[best]))
                best = i;
        }
        current = best;
        if (best == -1) { t = t - quantum + 1; continue; }
        for (int k = t; k < t + quantum && k < lastTime; k++)
            timeline[k][best] = '*';
    }
}
void printTrace(const string& title) {
    printf("%-6s", title.c_str());
    for (int t = 0; t <= lastTime; t++) printf("%d ", t % 10);
    printf("\n------------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        printf("%c     |", procs[i].name);
        for (int t = 0; t < lastTime; t++) printf("%c|", timeline[t][i]);
        printf(" \n");
    }
    printf("------------------------------------------------\n\n");
}

void printStats(const string& title) {
    printf("%s\n", title.c_str());
    printf("Process    |");
    for (auto& p : procs) printf("  %c  |", p.name);
    printf("\nArrival    |");
    for (auto& p : procs) printf("%3d  |", p.arrival);
    printf("\nService    |");
    for (auto& p : procs) printf("%3d  |", p.service);
    printf(" Mean|\nFinish     |");
    for (int i = 0; i < n; i++) printf("%3d  |", finish[i]);
    printf("-----|\nTurnaround |");
    double sumTurn = 0, sumNorm = 0;
    for (int i = 0; i < n; i++) {
        int turn = finish[i] - procs[i].arrival;
        sumTurn += turn;
        sumNorm += (double)turn / procs[i].service;
        printf("%3d  |", turn);
    }
    printf("%5.2f|\nNormTurn   |", sumTurn / n);
    for (int i = 0; i < n; i++)
        printf("%5.2f|", (double)(finish[i] - procs[i].arrival) / procs[i].service);
    printf("%5.2f|\n\n", sumNorm / n);
}

int main() {
    string mode, policies, line;
    cin >> mode >> policies >> lastTime >> n;
    getline(cin, line);
    for (int i = 0; i < n; i++) {
        getline(cin, line);
        Process p;
        sscanf(line.c_str(), " %c,%d,%d", &p.name, &p.arrival, &p.service);
        procs.push_back(p);
    }

    stringstream ss(policies);
    string policy;
    while (getline(ss, policy, ',')) {
        int id = policy[0] - '0';
        int q = 0;
        if (policy.size() > 2) q = stoi(policy.substr(2));
        string title;
        reset();
        if (id == 1) { fcfs(); title = "FCFS"; }
        else if (id == 2) { rr(q); title = "RR-" + to_string(q); }
        else if (id == 3) { nonPreemptive(false); title = "SPN"; }
        else if (id == 4) { srt(); title = "SRT"; }
        else if (id == 5) { nonPreemptive(true); title = "HRRN"; }
        else if (id == 6) { feedback(false); title = "FB-1"; }
        else if (id == 7) { feedback(true); title = "FB-2i"; }
        else if (id == 8) { aging(q); title = "Aging"; }
        fillWaiting();
        if (mode == "trace") printTrace(title);
        else printStats(title);
    }
    return 0;
}