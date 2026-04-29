#include "Scoreboard.h"

using namespace std;

Scoreboard::Scoreboard() {}
Scoreboard::~Scoreboard() {}

void Scoreboard::updateScore(int studentId, int score) {
    unique_lock<mutex> lock(boardMutex);
    scores[studentId] = score;
}

int Scoreboard::getScore(int studentId) {
    unique_lock<mutex> lock(boardMutex);
    auto it = scores.find(studentId);
    if (it != scores.end()) {
        return it->second;
    }
    return 0;
}

map<int, int> Scoreboard::getAllScores() {
    unique_lock<mutex> lock(boardMutex);
    return scores;
}

void Scoreboard::resetScores() {
    unique_lock<mutex> lock(boardMutex);
    scores.clear();
}
