#ifndef INCECT_RTOS_H
#define INCECT_RTOS_H

#include <Arduino.h>

// =====================================================
// Mini RTOS for ESP8266 (FreeRTOS-style API, cooperative)
//  - Tasks with names, priorities, periods
//  - Message queue (xQueueSend / xQueueReceive style)
//  - Per-task run statistics
// =====================================================

// ---------- QUEUE ----------
template <typename T, uint8_t N>
class InsectQueue {
public:
    // Post an item. If full, the OLDEST item is dropped (newest command wins).
    bool send(const T& item) {
        bool dropped = false;
        if (count >= N) {
            tail = (tail + 1) % N;
            count--;
            dropped = true;
        }
        buf[head] = item;
        head = (head + 1) % N;
        count++;
        return !dropped;
    }

    bool receive(T& item) {
        if (count == 0) return false;
        item = buf[tail];
        tail = (tail + 1) % N;
        count--;
        return true;
    }

    uint8_t waiting() const { return count; }

private:
    T buf[N];
    uint8_t head = 0;
    uint8_t tail = 0;
    uint8_t count = 0;
};

// ---------- COMMANDS (Blynk -> control task) ----------
enum InsectCmdType : uint8_t {
    CMD_SERVO = 1,
    CMD_ULTRASONIC = 2
};

struct InsectCommand {
    InsectCmdType type;
    int32_t value;
};

static InsectQueue<InsectCommand, 8> insectCmdQueue;

// ---------- SCHEDULER ----------
class InsectRTOS {
public:
    typedef void (*TaskFn)();

    int createTask(const char* name, TaskFn fn, uint32_t periodMs, uint8_t priority) {
        if (count >= MAX_TASKS) return -1;
        const int id = count;

        tasks[id].name = name;
        tasks[id].fn = fn;
        tasks[id].period = periodMs;
        tasks[id].last = millis();
        tasks[id].priority = priority;
        tasks[id].runs = 0;
        tasks[id].maxUs = 0;
        tasks[id].suspended = false;

        // keep 'order' sorted by priority, highest first
        int pos = count;
        while (pos > 0 && tasks[order[pos - 1]].priority < priority) {
            order[pos] = order[pos - 1];
            pos--;
        }
        order[pos] = id;

        count++;
        return id;
    }

    // Like vTaskDelay: change how long until the task runs again.
    void delayTask(int id, uint32_t periodMs) {
        if (id >= 0 && id < count) tasks[id].period = periodMs;
    }

    void suspendTask(int id) { if (id >= 0 && id < count) tasks[id].suspended = true; }
    void resumeTask(int id)  { if (id >= 0 && id < count) tasks[id].suspended = false; }

    // Call from loop(). Runs the highest-priority due task first, and after
    // every task it re-checks from the top so high priority always wins.
    void run() {
        int executed = 0;
        for (int i = 0; i < count; i++) {
            Task& t = tasks[order[i]];
            if (t.suspended) continue;

            const uint32_t now = millis();
            if ((uint32_t)(now - t.last) < t.period) continue;

            t.last = now;
            const uint32_t startUs = micros();
            t.fn();
            const uint32_t durUs = micros() - startUs;

            t.runs++;
            if (durUs > t.maxUs) t.maxUs = durUs;

            if (++executed >= count * 2) break;   // safety: never starve loop()
            i = -1;                               // restart from highest priority
        }
        yield();   // feed WiFi stack + watchdog
    }

    void printStats() {
        Serial.println(F("[RTOS] task            prio    runs   max_ms"));
        for (int i = 0; i < count; i++) {
            Task& t = tasks[order[i]];
            Serial.printf("[RTOS] %-14s %4u %7lu %8lu\n",
                          t.name, t.priority,
                          (unsigned long)t.runs,
                          (unsigned long)(t.maxUs / 1000UL));
            t.maxUs = 0;   // show worst case per interval
        }
    }

private:
    static const int MAX_TASKS = 12;

    struct Task {
        const char* name;
        TaskFn fn;
        uint32_t period;
        uint32_t last;
        uint8_t priority;
        uint32_t runs;
        uint32_t maxUs;
        bool suspended;
    };

    Task tasks[MAX_TASKS];
    int order[MAX_TASKS];
    int count = 0;
};

#endif