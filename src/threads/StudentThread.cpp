#include "StudentThread.h"
#include <iostream>
#include <random>
#include <chrono>
#include <thread>
#include <mutex>

using namespace std;

extern mutex coutMutex;

StudentThread::StudentThread(int id, QuestionBank& bank, Scoreboard& board, SubmissionQueue& queue, int timerSec, GuiState& state)
    : studentId(id), questionBank(bank), scoreboard(board), submissionQueue(queue), guiState(state), timer(timerSec, id, state) {}

StudentThread::~StudentThread() {}

void StudentThread::operator()() {
    if (guiState.globalCancel) return;

    {
        lock_guard<mutex> lock(coutMutex);
        cout << "Student " << studentId << ": Starting quiz..." << endl;
    }

    timer.start();

    vector<Question> questions = questionBank.getRandomSubset(5);
    vector<char> studentAnswers;
    
    random_device rd;
    mt19937 g(rd());
    uniform_int_distribution<> distSeconds(1, 4);
    uniform_int_distribution<> distOption(0, 3);
    const char options[] = {'A', 'B', 'C', 'D'};

    int correctCount = 0;

    for (size_t i = 0; i < questions.size(); ++i) {
        if (guiState.globalCancel) return;

        if (timer.isExpired()) {
            lock_guard<mutex> lock(coutMutex);
            cout << "Student " << studentId << ": Time expired! Submitting current score..." << endl;
            
            lock_guard<mutex> guiLock(guiState.guiMutex);
            guiState.students[studentId - 1].timedOut = true;
            break;
        }

        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Student " << studentId << ": Answering question " << (i + 1) << "..." << endl;
        }
        
        {
            lock_guard<mutex> guiLock(guiState.guiMutex);
            guiState.students[studentId - 1].currentQuestion = questions[i].questionText;
        }

        int sleepSecs = distSeconds(g);
        for (int step = 0; step < sleepSecs * 10; ++step) {
            this_thread::sleep_for(chrono::milliseconds(100));
            if (guiState.globalCancel) return;
        }
        
        if (timer.isExpired()) {
            lock_guard<mutex> lock(coutMutex);
            cout << "Student " << studentId << ": Time expired! Submitting current score..." << endl;
            
            lock_guard<mutex> guiLock(guiState.guiMutex);
            guiState.students[studentId - 1].timedOut = true;
            break;
        }

        char ans = options[distOption(g)];
        studentAnswers.push_back(ans);
        if (ans == questions[i].correctAnswer) {
            correctCount++;
        }
        {
            lock_guard<mutex> guiLock(guiState.guiMutex);
            guiState.students[studentId - 1].currentScore = correctCount;
        }
    }

    if (!timer.isExpired()) {
        timer.stop();
    }

    if (guiState.globalCancel) return;

    {
        lock_guard<mutex> lock(coutMutex);
        cout << "Student " << studentId << ": Waiting for submission slot..." << endl;
    }

    {
        lock_guard<mutex> guiLock(guiState.guiMutex);
        guiState.students[studentId - 1].isWaiting = true;
    }

    submissionQueue.acquire();
    if (guiState.globalCancel) {
        submissionQueue.release();
        return;
    }

    {
        lock_guard<mutex> guiLock(guiState.guiMutex);
        guiState.students[studentId - 1].isWaiting = false;
    }

    {
        lock_guard<mutex> lock(coutMutex);
        cout << "Student " << studentId << ": Submitting answers..." << endl;
    }
    
    for (int step = 0; step < 10; ++step) {
        this_thread::sleep_for(chrono::milliseconds(100));
        if (guiState.globalCancel) {
            submissionQueue.release();
            return;
        }
    }
    
    scoreboard.updateScore(studentId, correctCount);

    {
        lock_guard<mutex> lock(coutMutex);
        cout << "Student " << studentId << ": Final score = " << correctCount << "/5" << endl;
    }
    
    {
        lock_guard<mutex> guiLock(guiState.guiMutex);
        guiState.students[studentId - 1].isFinished = true;
        guiState.students[studentId - 1].currentScore = correctCount;
    }

    submissionQueue.release();
}
