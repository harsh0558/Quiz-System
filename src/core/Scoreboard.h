#pragma once

#include <map>
#include <mutex>

using namespace std;

class Scoreboard {
public:
    Scoreboard();
    ~Scoreboard();

    void updateScore(int studentId, int score);
    int getScore(int studentId);
    map<int, int> getAllScores();
    void resetScores();

private:
    map<int, int> scores;
    mutable mutex boardMutex;
};
