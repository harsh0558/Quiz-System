#pragma once
#include <cstring>

using namespace std;

struct AppConfig {
    int numStudents = 5;
    int numAdmins = 2;
    int timerSeconds = 30;
    int maxConcurrent = 2;
    char csvPath[256] = "data/questions.csv";
};
