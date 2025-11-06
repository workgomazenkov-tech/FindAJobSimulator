#include "StateMachine.h"
#include <thread>

int main() {
    std::recursive_mutex mutex;
    std::atomic<bool> shouldStopMachine{false};
	const auto machine = std::make_shared<StateMachine>(mutex);
    machine->init();

    // Updating machine
    std::thread thread1([&machine, &shouldStopMachine]() {
        while (!shouldStopMachine.load()) {
            machine->update();
        }
    });

    // Sending events to machine
    std::thread thread2([&machine, &shouldStopMachine]() {
        machine->processEvent(EventType::FoundAPosition);
        machine->processEvent(EventType::InterviewProcessing);
        machine->processEvent(EventType::Rejection);

        // test of unexpected event
        machine->processEvent(EventType::Rejection);

        std::this_thread::sleep_for(std::chrono::seconds(1));
        machine->processEvent(EventType::PullYourselfTogether);

        std::this_thread::sleep_for(std::chrono::seconds(1));
        machine->processEvent(EventType::FoundAPosition);

        std::this_thread::sleep_for(std::chrono::seconds(1));
        machine->processEvent(EventType::InterviewProcessing);

        std::this_thread::sleep_for(std::chrono::seconds(5));
        machine->processEvent(EventType::InterviewProcessing);

        std::this_thread::sleep_for(std::chrono::seconds(5));
        machine->processEvent(EventType::InterviewProcessing);

        std::this_thread::sleep_for(std::chrono::seconds(60));
        shouldStopMachine.store(true);
    });

    thread1.join();
    thread2.join();
    return 0;
}