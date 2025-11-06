#pragma once
#include <unordered_set>
#include <memory>
#include <chrono>

enum class EventType {
    Rejection,
    PullYourselfTogether,
    FoundAPosition,
    InterviewProcessing,
    PositiveFeedback,
    PassedAllTheStages
};

class StateMachine;
// Base class for states. Each state has its own rules for transitioning to the next state.
// A state can have multiple possible transitions to other states.
class StateBase {
    public:
        explicit StateBase(const std::weak_ptr<StateMachine>& machine) : m_machine(machine) {}
        // Virtual destructor is required for proper use of polymorphism
        virtual ~StateBase() = default;
        virtual void update() {}

        void handleEvent(const EventType& event);
        virtual void onExit();
        virtual void onEnter();
        // We are going to use string literals, so string_view will be safe. Also, it is a way of avoiding unnecessary memory allocation
        [[nodiscard]] virtual std::string_view getName() const = 0;
    
    protected:
        virtual bool doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) { return true; };
        void logUnexpectedEvent(const EventType& event) const;
        void processEvent(const EventType& event) const;

    private:
        // A State must not own the StateMachine, otherwise a destruction error would occur.
        // The StateMachine owns its States: destroying the StateMachine destroys its States,
        // which would in turn attempt to destroy the StateMachine again.
        std::weak_ptr<StateMachine> m_machine;
};

class StateMachine : public std::enable_shared_from_this<StateMachine> {
    public:
        explicit StateMachine(std::recursive_mutex& mutex): m_mutex(mutex) {}
        void init();
        void update() const;
        void processEvent(const EventType& event) const;
        bool transitionTo(const std::shared_ptr<StateBase>& newState);

    private:
        void addState(const std::shared_ptr<StateBase>& state);
        bool checkStateExists(const std::shared_ptr<StateBase>& state) const;
        std::shared_ptr<StateBase> getCurrentState() const;
        bool forceSetState(const std::shared_ptr<StateBase>& state);
        
    private:
        // StateMachine is an owner of states
        std::unordered_set<std::shared_ptr<StateBase> > m_states;
        std::weak_ptr<StateBase> m_currentState;
        std::recursive_mutex& m_mutex;
};

class ApplyingForAJob : public StateBase {
    public:
        explicit ApplyingForAJob(const std::weak_ptr<StateMachine>& machine): StateBase(machine) {}
        [[nodiscard]] std::string_view getName() const override { return "Applying for a job"; }

    protected:
        bool doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) override;
    
    public:
        // StateMachine is an owner of states, so we can use weak_ptr. Also, it's a protection from recursive destruction
        std::weak_ptr<StateBase> m_nextState; 
};

class InterviewState : public StateBase {
    public:
        explicit InterviewState(const std::weak_ptr<StateMachine>& machine): StateBase(machine) {}
        [[nodiscard]] std::string_view getName() const override { return "Interview"; }

protected:
    bool doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) override;

    public:
        std::weak_ptr<StateBase> m_nextState;
};

class FeedbackState : public StateBase {
    public:
        explicit FeedbackState(const std::weak_ptr<StateMachine>& machine): StateBase(machine) {}
        [[nodiscard]] std::string_view getName() const override { return "Feedback processing"; }

protected:
    bool doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) override;

        void onEnter() override;
        void update() override;

    public:
        std::weak_ptr<StateBase> m_nextState;
        std::weak_ptr<StateBase> m_rejectionState;
        std::weak_ptr<StateBase> m_offerState;

    private:
        class Timer {
            public:
                void update();
                void start(float maxTime);
                void stop();
                [[nodiscard]] bool isFinished() const { return m_isFinished; }

            private:
                bool m_isFinished = true;
                float m_maxTime = 0.f;
                std::chrono::steady_clock::time_point m_startTime {};
        };

        Timer m_timer;
        const size_t m_maxIteration = 3;
        size_t m_currIteration = 0;
};

class CryingState : public StateBase {
public:
    explicit CryingState(const std::weak_ptr<StateMachine>& machine): StateBase(machine) {}
    [[nodiscard]] std::string_view getName() const override { return "Crying"; }

protected:
    bool doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) override;

public:
    std::weak_ptr<StateBase> m_nextState;
};

class ReceivingAnOfferState : public StateBase {
public:
    explicit ReceivingAnOfferState(const std::weak_ptr<StateMachine>& machine): StateBase(machine) {}
    [[nodiscard]] std::string_view getName() const override { return "Receiving an offer"; }
};