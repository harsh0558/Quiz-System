#pragma once

#include "core/QuestionBank.h"
#include "core/Scoreboard.h"
#include "core/SubmissionQueue.h"
#include "threads/TimerThread.h"
#include "gui/GuiState.h"

using namespace std;

class StudentThread {
public:
    StudentThread(int id, QuestionBank& bank, Scoreboard& board, SubmissionQueue& queue, int timerSec, GuiState& state);
    ~StudentThread();

    void operator()();

private:
    int studentId;
    QuestionBank& questionBank;
    Scoreboard& scoreboard;
    SubmissionQueue& submissionQueue;
    GuiState& guiState;
    TimerThread timer;
};
