#ifndef INCECT_SCHEDULER_H
#define INCECT_SCHEDULER_H

#include <Arduino.h>

// Tiny cooperative scheduler (RTOS-like). Tasks must return quickly.
class InsectScheduler {
public:
    typedef void (*TaskFn)();

    int add(TaskFn fn, uint32_t periodMs) {
        if (count >= MAX_TASKS) return -1;
        tasks[count] = {fn, periodMs, millis()};
        return count++;
    }

    void setPeriod(int id, uint32_t periodMs) {
        if (id >= 0 && id < count) tasks[id].period = periodMs;
    }

    void run() {
        const uint32_t now = millis();
        for (int i = 0; i < count; i++) {
            if ((uint32_t)(now - tasks[i].last) >= tasks[i].period) {
                tasks[i].last = now;
                tasks[i].fn();
            }
        }
        yield();   // keep WiFi stack + watchdog happy
    }

private:
    static const int MAX_TASKS = 10;
    struct Task { TaskFn fn; uint32_t period; uint32_t last; };
    Task tasks[MAX_TASKS];
    int count = 0;
};

#endif