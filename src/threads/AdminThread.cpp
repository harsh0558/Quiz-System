#include "AdminThread.h"
#include <iostream>
#include <random>
#include <chrono>
#include <thread>
#include <mutex>

using namespace std;

extern mutex coutMutex;

AdminThread::AdminThread(int id, QuestionBank& bank)
    : adminId(id), questionBank(bank) {}

AdminThread::~AdminThread() {}

void AdminThread::operator()() {
    random_device rd;
    mt19937 g(rd());
    uniform_int_distribution<> delayDist(200, 500);
    uniform_int_distribution<> actDist(0, 1);

    size_t count = questionBank.getSize();
    {
        lock_guard<mutex> lock(coutMutex);
        cout << "Admin " << adminId << ": Reading question bank... (" << count << " questions found)" << endl;
    }

    this_thread::sleep_for(chrono::milliseconds(delayDist(g)));

    int action = actDist(g);
    if (action == 0 && count > 0) {
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Admin " << adminId << ": Deleting a question from the bank." << endl;
        }
        questionBank.deleteQuestion(count - 1);
    } else {
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Admin " << adminId << ": Adding a new question to the bank." << endl;
        }
        Question dummy;
        dummy.questionText = "Dummy Question added by Admin " + to_string(adminId);
        dummy.options[0] = "A";
        dummy.options[1] = "B";
        dummy.options[2] = "C";
        dummy.options[3] = "D";
        dummy.correctAnswer = 'A';
        questionBank.addQuestion(dummy);
    }

    this_thread::sleep_for(chrono::milliseconds(delayDist(g)));

    size_t newCount = questionBank.getSize();
    {
        lock_guard<mutex> lock(coutMutex);
        cout << "Admin " << adminId << ": Done. Question bank now has " << newCount << " questions." << endl;
    }
}
