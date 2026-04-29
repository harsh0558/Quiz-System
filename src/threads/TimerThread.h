#pragma once

#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include "gui/GuiState.h"

using namespace std;

class TimerThread {
public:
    TimerThread(int durationSeconds, int studentId, GuiState& state);
    ~TimerThread();

    void start();
    void stop();
    bool isExpired() const;

private:
    void run();

    int duration;
    int studentId;
    GuiState& guiState;
    thread worker;
    mutex mtx;
    condition_variable cv;
    bool stopRequested;
    atomic<bool> expired;
};
