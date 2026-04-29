#pragma once

#include <semaphore.h>
#include <atomic>

using namespace std;

class SubmissionQueue {
public:
    explicit SubmissionQueue(int maxConcurrent = 2);
    ~SubmissionQueue();

    void acquire();
    void release();
    int getWaitingCount();
    void cancel();

private:
    sem_t queueSemaphore;
    atomic<bool> cancelled{false};
};
