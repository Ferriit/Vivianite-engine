#include <thread>
#include <chrono>

int start_engine(bool draw_framebuffer);
extern std::atomic_bool stop;

int main() {
    int status = start_engine(true);

    while (!stop.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return status;
}
