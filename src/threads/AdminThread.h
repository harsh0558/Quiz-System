#pragma once

#include "core/QuestionBank.h"

using namespace std;

class AdminThread {
public:
    AdminThread(int id, QuestionBank& bank);
    ~AdminThread();

    void operator()();

private:
    int adminId;
    QuestionBank& questionBank;
};
