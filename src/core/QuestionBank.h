#pragma once

#include <string>
#include <vector>
#include <shared_mutex>
#include <random>

using namespace std;

struct Question {
    string questionText;
    string options[4];
    char correctAnswer;
};

class QuestionBank {
public:
    QuestionBank();
    ~QuestionBank();

    bool loadFromCSV(const string& filepath);
    vector<Question> getRandomSubset(size_t n);

    void addQuestion(const Question& q);
    void deleteQuestion(size_t index);

    size_t getSize() const;

private:
    vector<Question> questions;
    mutable shared_mutex bankMutex;
};
