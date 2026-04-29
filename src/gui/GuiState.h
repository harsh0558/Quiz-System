#pragma once
#include <vector>
#include <string>
#include <mutex>
#include <atomic>

using namespace std;

struct StudentStatus {
    int id = 0;
    string currentQuestion = "";
    int currentScore = 0;
    int timeRemaining = 0;
    int maxTime = 30;
    bool isWaiting = false;
    bool isFinished = false;
    bool timedOut = false;
};

struct GuiState {
    vector<StudentStatus> students;
    bool simulationRunning = false;
    atomic<bool> globalCancel{false};
    mutable mutex guiMutex;
};
