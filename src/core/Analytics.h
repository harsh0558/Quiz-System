#pragma once

#include "core/Scoreboard.h"
#include <mutex>
#include <thread>
#include <atomic>

using namespace std;

struct AnalyticsData {
    float mean = 0.0f;
    float median = 0.0f;
    int highest = 0;
    int lowest = 0;
    int totalStudents = 0;
};

class Analytics {
public:
    explicit Analytics(Scoreboard& board);
    ~Analytics();

    void compute();
    AnalyticsData getData() const;
    void startBackgroundThread();
    void stop();

private:
    void run();

    Scoreboard& scoreboard;
    AnalyticsData data;
    mutable mutex dataMutex;

    thread worker;
    atomic<bool> running;
};
