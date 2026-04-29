#include "SubmissionQueue.h"

using namespace std;

SubmissionQueue::SubmissionQueue(int maxConcurrent) {
    sem_init(&queueSemaphore, 0, maxConcurrent);
}

SubmissionQueue::~SubmissionQueue() {
    sem_destroy(&queueSemaphore);
}

void SubmissionQueue::acquire() {
    sem_wait(&queueSemaphore);
}

void SubmissionQueue::release() {
    sem_post(&queueSemaphore);
}

int SubmissionQueue::getWaitingCount() {
    int sval = 0;
    sem_getvalue(&queueSemaphore, &sval);
    return sval;
}

void SubmissionQueue::cancel() {
    cancelled = true;
    for (int i = 0; i < 50; ++i) {
        sem_post(&queueSemaphore);
    }
}
