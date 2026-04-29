#include "QuestionBank.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <mutex>

using namespace std;

QuestionBank::QuestionBank() {}
QuestionBank::~QuestionBank() {}

bool QuestionBank::loadFromCSV(const string& filepath) {
    unique_lock<shared_mutex> lock(bankMutex);

    ifstream file(filepath);
    if (!file.is_open()) {
        cerr << "Failed to open CSV file: " << filepath << endl;
        return false;
    }

    string line;
    if (!getline(file, line)) {
        return false;
    }

    questions.clear();

    while (getline(file, line)) {
        if (line.empty()) continue;

        vector<string> tokens;
        string currentToken;
        bool inQuotes = false;
        
        for (char c : line) {
            if (c == '"') {
                inQuotes = !inQuotes;
            } else if (c == ',' && !inQuotes) {
                tokens.push_back(currentToken);
                currentToken.clear();
            } else {
                currentToken += c;
            }
        }
        tokens.push_back(currentToken);

        if (tokens.size() >= 6) {
            Question q;
            q.questionText = tokens[0];
            q.options[0] = tokens[1];
            q.options[1] = tokens[2];
            q.options[2] = tokens[3];
            q.options[3] = tokens[4];
            
            string ansStr = tokens[5];
            if (!ansStr.empty()) {
                q.correctAnswer = ansStr[0];
            } else {
                q.correctAnswer = 'A';
            }
            questions.push_back(q);
        }
    }

    return true;
}

vector<Question> QuestionBank::getRandomSubset(size_t n) {
    shared_lock<shared_mutex> lock(bankMutex);
    
    vector<Question> subset = questions;
    
    random_device rd;
    mt19937 g(rd());
    shuffle(subset.begin(), subset.end(), g);
    
    if (n < subset.size()) {
        subset.resize(n);
    }
    
    return subset;
}

void QuestionBank::addQuestion(const Question& q) {
    unique_lock<shared_mutex> lock(bankMutex);
    questions.push_back(q);
}

void QuestionBank::deleteQuestion(size_t index) {
    unique_lock<shared_mutex> lock(bankMutex);
    if (index < questions.size()) {
        questions.erase(questions.begin() + index);
    }
}

size_t QuestionBank::getSize() const {
    shared_lock<shared_mutex> lock(bankMutex);
    return questions.size();
}
