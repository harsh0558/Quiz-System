#include "TimerThread.h"
#include <chrono>

using namespace std;

TimerThread::TimerThread(int durationSeconds, int studentId, GuiState& state) 
    : duration(durationSeconds), studentId(studentId), guiState(state), stopRequested(false), expired(false) {}

TimerThread::~TimerThread() {
    stop();
}

void TimerThread::start() {
    stopRequested = false;
    expired = false;
    worker = thread(&TimerThread::run, this);
}

void TimerThread::stop() {
    {
        lock_guard<mutex> lock(mtx);
        stopRequested = true;
    }
    cv.notify_all();
    if (worker.joinable()) {
        worker.join();
    }
}

bool TimerThread::isExpired() const {
    return expired.load();
}

void TimerThread::run() {
    auto startTime = chrono::steady_clock::now();
    while (true) {
        unique_lock<mutex> lock(mtx);
        
        auto elapsed = chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - startTime).count();
        int remaining = duration - static_cast<int>(elapsed);
        if (remaining < 0) remaining = 0;
        
        {
            lock_guard<mutex> guiLock(guiState.guiMutex);
            if (studentId - 1 >= 0 && studentId - 1 < (int)guiState.students.size()) {
                guiState.students[studentId - 1].timeRemaining = remaining;
            }
        }

        if (remaining <= 0) {
            expired.store(true);
            break;
        }

        if (cv.wait_for(lock, chrono::seconds(1), [this]() { return stopRequested; })) {
            expired.store(false);
            break;
        }
    }
}
