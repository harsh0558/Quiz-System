#include "Analytics.h"
#include <numeric>
#include <algorithm>
#include <vector>
#include <chrono>

using namespace std;

Analytics::Analytics(Scoreboard& board) : scoreboard(board), running(false) {}

Analytics::~Analytics() {
    stop();
}

void Analytics::compute() {
    auto allScores = scoreboard.getAllScores();
    int total = allScores.size();

    if (total == 0) {
        lock_guard<mutex> lock(dataMutex);
        data.mean = 0.0f;
        data.median = 0.0f;
        data.highest = 0;
        data.lowest = 0;
        data.totalStudents = 0;
        return;
    }

    vector<int> scoresList;
    scoresList.reserve(total);
    for (const auto& pair : allScores) {
        scoresList.push_back(pair.second);
    }

    sort(scoresList.begin(), scoresList.end());

    int lowest = scoresList.front();
    int highest = scoresList.back();
    
    float mean = 0.0f;
    long long sum = 0;
    for (int s : scoresList) sum += s;
    mean = static_cast<float>(sum) / total;

    float median = 0.0f;
    if (total % 2 == 0) {
        median = (scoresList[total / 2 - 1] + scoresList[total / 2]) / 2.0f;
    } else {
        median = scoresList[total / 2];
    }

    {
        lock_guard<mutex> lock(dataMutex);
        data.totalStudents = total;
        data.highest = highest;
        data.lowest = lowest;
        data.mean = mean;
        data.median = median;
    }
}

AnalyticsData Analytics::getData() const {
    lock_guard<mutex> lock(dataMutex);
    return data;
}

void Analytics::startBackgroundThread() {
    if (running) return;
    running = true;
    worker = thread(&Analytics::run, this);
}

void Analytics::stop() {
    running = false;
    if (worker.joinable()) {
        worker.join();
    }
}

void Analytics::run() {
    while (running) {
        compute();
        this_thread::sleep_for(chrono::milliseconds(500));
    }
}
