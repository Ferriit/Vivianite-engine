#include "include.hpp"

namespace vivianite {
namespace Scheduler {
    void Task::execute() {
        if (callback)
            callback();
    }
    
    void Scheduler::add_task(Task tsk) {
        tsk.r_ctx = this->r_ctx;

        std::lock_guard<std::mutex> lock(tasks_mutex);

        l_ctx->log(Logging::INFO, "Scheduler: Adding task #{}", tasks.size());

        if (tsk.run_type == Task::EVERY_FRAME && tsk.multi_threaded) {
            l_ctx->log(Logging::WARNING,
                "Unable to add task #{}, as it's EVERY_FRAME, multi_threaded",
                tasks.size());
            return;
        }

        timestamp now = Time().get_time();

        if (tsk.run_type == Task::ONCE || tsk.run_type == Task::INTERVAL)
            tsk.next_run = now + tsk.delay;
        else if (tsk.run_type == Task::ASAP || tsk.run_type == Task::EVERY_FRAME)
            tsk.next_run = now;
        else if (tsk.run_type == Task::ABS)
            tsk.next_run = tsk.delay;

        tasks.push_back(std::move(tsk));
    }

    std::vector<std::function<void()>> Scheduler::get_next_tasks(bool multi_threaded) {
        std::lock_guard<std::mutex> lock(tasks_mutex);

        timestamp now = Time().get_time();
        std::vector<std::function<void()>> callbacks;

        for (Task& tsk : tasks) {
            if (tsk.multi_threaded != multi_threaded)
                continue;

            if (tsk.next_run == -1 || now < tsk.next_run)
                continue;

            if (tsk.run_type == Task::EVERY_FRAME)
                tsk.next_run = now;
            else if (tsk.run_type == Task::INTERVAL)
                tsk.next_run += tsk.interval;
            else
                tsk.next_run = -1;

            callbacks.push_back(tsk.callback);
        }

        return callbacks;
    }

    void Scheduler::main_loop() {
        std::thread t_loop([this]() {
            thread_loop();
        });

        while (running) {
            auto callbacks = get_next_tasks(false);

            for (const auto& callback : callbacks) {
                if (callback)
                    callback();
            }
        }

        t_loop.join();
    }

    void Scheduler::thread_loop() {
        while (running) {
            auto callbacks = get_next_tasks(true);

            for (const auto& callback : callbacks) {
                if (callback)
                    callback();
            }
        }
    }
};
};
