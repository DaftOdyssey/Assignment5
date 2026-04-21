/*
=============================================================================
Title        : assignment_5.cpp
Description  : Process scheduling simulation assignment.
Author       : Ruben Gutierrez (R#11579391)
Date         : 04/20/2026
Version      : 1.0
Usage        : Compile and run this program using the GNU C++ compiler.
Notes        : Simulates FCFS, Round Robin, SPN, SRT, HRRN, and Feedback
               scheduling and writes one output trace file per policy.
C++ Version  : C++17
=============================================================================
*/
#include <algorithm>
#include <deque>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

constexpr int TIME_SLICE_MS = 10;

struct Process {
    std::string id;
    int arrival = 0;      // measured in 10ms units
    int service = 0;      // measured in 10ms units
    int remaining = 0;    // measured in 10ms units
    int index = 0;        // original input order, used for FCFS tiebreaking
};

static std::vector<Process> readProcesses(const std::string& file_name) {
    std::ifstream input(file_name);
    std::vector<Process> processes;

    std::string id;
    int arrival_ms;
    int service_ms;
    int index = 0;

    while (input >> id >> arrival_ms >> service_ms) {
        Process p;
        p.id = id;
        p.arrival = arrival_ms / TIME_SLICE_MS;
        p.service = service_ms / TIME_SLICE_MS;
        p.remaining = p.service;
        p.index = index++;
        processes.push_back(p);
    }

    return processes;
}

static void writeTrace(const std::string& file_name, const std::vector<std::string>& trace) {
    std::ofstream output(file_name);
    for (const std::string& item : trace) {
        output << item << '\n';
    }
}

static void addArrivals(const std::vector<Process>& processes,
                        int& next_arrival,
                        int current_time,
                        std::deque<int>& ready_queue) {
    while (next_arrival < static_cast<int>(processes.size()) &&
           processes[next_arrival].arrival <= current_time) {
        ready_queue.push_back(next_arrival);
        ++next_arrival;
    }
}

static bool allDone(const std::vector<Process>& processes) {
    return std::all_of(processes.begin(), processes.end(), [](const Process& p) {
        return p.remaining <= 0;
    });
}

static std::vector<std::string> simulateFCFS(std::vector<Process> processes) {
    std::vector<std::string> trace;
    std::deque<int> ready_queue;
    int current_time = 0;
    int next_arrival = 0;
    int completed = 0;

    while (completed < static_cast<int>(processes.size())) {
        addArrivals(processes, next_arrival, current_time, ready_queue);

        if (ready_queue.empty()) {
            trace.emplace_back("IDLE");
            ++current_time;
            continue;
        }

        int current = ready_queue.front();
        ready_queue.pop_front();

        while (processes[current].remaining > 0) {
            trace.push_back(processes[current].id);
            --processes[current].remaining;
            ++current_time;
            addArrivals(processes, next_arrival, current_time, ready_queue);
        }

        ++completed;
    }

    return trace;
}

static std::vector<std::string> simulateRR(std::vector<Process> processes, int quantum) {
    std::vector<std::string> trace;
    std::deque<int> ready_queue;
    int current_time = 0;
    int next_arrival = 0;
    int completed = 0;

    while (completed < static_cast<int>(processes.size())) {
        addArrivals(processes, next_arrival, current_time, ready_queue);

        if (ready_queue.empty()) {
            trace.emplace_back("IDLE");
            ++current_time;
            continue;
        }

        int current = ready_queue.front();
        ready_queue.pop_front();

        int used = 0;
        while (used < quantum && processes[current].remaining > 0) {
            trace.push_back(processes[current].id);
            --processes[current].remaining;
            ++used;
            ++current_time;
            addArrivals(processes, next_arrival, current_time, ready_queue);
        }

        if (processes[current].remaining == 0) {
            ++completed;
        } else {
            ready_queue.push_back(current);
        }
    }

    return trace;
}

static int selectShortestService(const std::vector<Process>& processes,
                                 const std::deque<int>& ready_queue) {
    int best_position = 0;

    for (int i = 1; i < static_cast<int>(ready_queue.size()); ++i) {
        const Process& candidate = processes[ready_queue[i]];
        const Process& best = processes[ready_queue[best_position]];

        if (candidate.service < best.service ||
            (candidate.service == best.service && candidate.index < best.index)) {
            best_position = i;
        }
    }

    return best_position;
}

static std::vector<std::string> simulateSPN(std::vector<Process> processes) {
    std::vector<std::string> trace;
    std::deque<int> ready_queue;
    int current_time = 0;
    int next_arrival = 0;
    int completed = 0;

    while (completed < static_cast<int>(processes.size())) {
        addArrivals(processes, next_arrival, current_time, ready_queue);

        if (ready_queue.empty()) {
            trace.emplace_back("IDLE");
            ++current_time;
            continue;
        }

        int pos = selectShortestService(processes, ready_queue);
        int current = ready_queue[pos];
        ready_queue.erase(ready_queue.begin() + pos);

        while (processes[current].remaining > 0) {
            trace.push_back(processes[current].id);
            --processes[current].remaining;
            ++current_time;
            addArrivals(processes, next_arrival, current_time, ready_queue);
        }

        ++completed;
    }

    return trace;
}

static int selectShortestRemaining(const std::vector<Process>& processes, int current_time) {
    int best = -1;

    for (int i = 0; i < static_cast<int>(processes.size()); ++i) {
        if (processes[i].arrival > current_time || processes[i].remaining <= 0) continue;

        if (best == -1 ||
            processes[i].remaining < processes[best].remaining ||
            (processes[i].remaining == processes[best].remaining &&
             processes[i].index < processes[best].index)) {
            best = i;
        }
    }

    return best;
}

static std::vector<std::string> simulateSRT(std::vector<Process> processes) {
    std::vector<std::string> trace;
    int current_time = 0;

    while (!allDone(processes)) {
        int current = selectShortestRemaining(processes, current_time);

        if (current == -1) {
            trace.emplace_back("IDLE");
            ++current_time;
            continue;
        }

        trace.push_back(processes[current].id);
        --processes[current].remaining;
        ++current_time;
    }

    return trace;
}

static int selectHighestResponseRatio(const std::vector<Process>& processes,
                                      const std::deque<int>& ready_queue,
                                      int current_time) {
    int best_position = 0;

    for (int i = 1; i < static_cast<int>(ready_queue.size()); ++i) {
        const Process& candidate = processes[ready_queue[i]];
        const Process& best = processes[ready_queue[best_position]];

        long long candidate_wait = current_time - candidate.arrival;
        long long best_wait = current_time - best.arrival;

        // simple math switch to avoid fp precision problems
        long long candidate_left = (candidate_wait + candidate.service) * best.service;
        long long best_left = (best_wait + best.service) * candidate.service;

        if (candidate_left > best_left ||
            (candidate_left == best_left && candidate.index < best.index)) {
            best_position = i;
        }
    }

    return best_position;
}

static std::vector<std::string> simulateHRRN(std::vector<Process> processes) {
    std::vector<std::string> trace;
    std::deque<int> ready_queue;
    int current_time = 0;
    int next_arrival = 0;
    int completed = 0;

    while (completed < static_cast<int>(processes.size())) {
        addArrivals(processes, next_arrival, current_time, ready_queue);

        if (ready_queue.empty()) {
            trace.emplace_back("IDLE");
            ++current_time;
            continue;
        }

        int pos = selectHighestResponseRatio(processes, ready_queue, current_time);
        int current = ready_queue[pos];
        ready_queue.erase(ready_queue.begin() + pos);

        while (processes[current].remaining > 0) {
            trace.push_back(processes[current].id);
            --processes[current].remaining;
            ++current_time;
            addArrivals(processes, next_arrival, current_time, ready_queue);
        }

        ++completed;
    }

    return trace;
}

static bool feedbackQueuesEmpty(const std::vector<std::deque<int>>& queues) {
    return std::all_of(queues.begin(), queues.end(), [](const std::deque<int>& q) {
        return q.empty();
    });
}

static void addFeedbackArrivals(const std::vector<Process>& processes,
                                int& next_arrival,
                                int current_time,
                                std::vector<std::deque<int>>& queues) {
    while (next_arrival < static_cast<int>(processes.size()) &&
           processes[next_arrival].arrival <= current_time) {
        queues[0].push_back(next_arrival);
        ++next_arrival;
    }
}

static std::vector<std::string> simulateFeedback(std::vector<Process> processes) {
    std::vector<std::string> trace;
    std::vector<std::deque<int>> queues(1);
    std::vector<int> level(processes.size(), 0);

    int current_time = 0;
    int next_arrival = 0;
    int completed = 0;

    while (completed < static_cast<int>(processes.size())) {
        addFeedbackArrivals(processes, next_arrival, current_time, queues);

        if (feedbackQueuesEmpty(queues)) {
            trace.emplace_back("IDLE");
            ++current_time;
            continue;
        }

        int q_level = 0;
        while (q_level < static_cast<int>(queues.size()) && queues[q_level].empty()) {
            ++q_level;
        }

        int current = queues[q_level].front();
        queues[q_level].pop_front();

        trace.push_back(processes[current].id);
        --processes[current].remaining;
        ++current_time;

        addFeedbackArrivals(processes, next_arrival, current_time, queues);

        if (processes[current].remaining == 0) {
            ++completed;
        } else {
            ++level[current];
            if (level[current] >= static_cast<int>(queues.size())) {
                queues.emplace_back();
            }
            queues[level[current]].push_back(current);
        }
    }

    return trace;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: assignment_5 <path_to_input_file>\n";
        return 1;
    }

    const std::string input_file_name = argv[1];
    std::ifstream test_input(input_file_name);
    if (!test_input) {
        std::cerr << "Error: Could not open input file.\n";
        return 1;
    }
    test_input.close();

    std::vector<Process> processes = readProcesses(input_file_name);

    writeTrace("fcfs.out", simulateFCFS(processes));
    writeTrace("rr_10.out", simulateRR(processes, 1));
    writeTrace("rr_40.out", simulateRR(processes, 4));
    writeTrace("spn.out", simulateSPN(processes));
    writeTrace("srt.out", simulateSRT(processes));
    writeTrace("hrrn.out", simulateHRRN(processes));
    writeTrace("feedback.out", simulateFeedback(processes));

    return 0;
}
