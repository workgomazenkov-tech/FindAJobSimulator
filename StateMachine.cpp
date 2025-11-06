#include "StateMachine.h"
#include <iostream>

void StateBase::handleEvent(const EventType& event) {
    if (m_machine.expired()) {
        std::cout << "State machine expired" << std::endl;
        return;
    }

    if (doHandleEvent(event, m_machine.lock())) {
        return;
    }

    logUnexpectedEvent(event);
}

void StateBase::onExit() {
    std::cout << "State '" << getName() << "' exited" << std::endl;
}

void StateBase::onEnter() {
    std::cout << "State '" << getName() << "' entered" << std::endl;
}

void StateBase::logUnexpectedEvent(const EventType& event) const {
    std::cout << "Unexpected event for state '" << getName() << "'" << std::endl;
}

void StateBase::processEvent(const EventType& event) const {
    if (m_machine.expired()) {
        std::cout << "State machine expired" << std::endl;
        return;
    }

    m_machine.lock()->processEvent(event);
}

void StateMachine::init() {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    const auto machine = shared_from_this();
    const auto applyingForAJobState = std::make_shared<ApplyingForAJob>(machine);
    const auto interviewState = std::make_shared<InterviewState>(machine);
    const auto feedbackState = std::make_shared<FeedbackState>(machine);
    const auto cryingState = std::make_shared<CryingState>(machine);
    const auto offerStateState = std::make_shared<ReceivingAnOfferState>(machine);

    applyingForAJobState->m_nextState = interviewState;
    interviewState->m_nextState = feedbackState;
    feedbackState->m_nextState = interviewState;
    feedbackState->m_rejectionState = cryingState;
    feedbackState->m_offerState = offerStateState;
    cryingState->m_nextState = applyingForAJobState;

    addState(applyingForAJobState);
    addState(interviewState);
    addState(feedbackState);
    addState(cryingState);
    addState(offerStateState);

    forceSetState(applyingForAJobState);
}

void StateMachine::update() const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (const auto currentState = getCurrentState()) {
        currentState->update();
    }
}

void StateMachine::addState(const std::shared_ptr<StateBase>& state) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    m_states.insert(state);
}

void StateMachine::processEvent(const EventType& event) const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (const auto currentState = getCurrentState()) {
        currentState->handleEvent(event);
    }
}

bool StateMachine::transitionTo(const std::shared_ptr<StateBase>& newState) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!checkStateExists(newState)) {
        return false;
    }

    if (const auto currentState = getCurrentState()) {
        currentState->onExit();
    }

    return forceSetState(newState);
}

std::shared_ptr<StateBase> StateMachine::getCurrentState() const {
    auto currentState = m_currentState.lock();
    if (!currentState) {
        std::cout << "Current state of StateMachine is null" << std::endl;
    }
    return currentState;
}

bool StateMachine::forceSetState(const std::shared_ptr<StateBase>& state) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!checkStateExists(state)) {
        return false;
    }

    m_currentState = state;
    state->onEnter();
    return true;
}

bool StateMachine::checkStateExists(const std::shared_ptr<StateBase>& state) const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!state) {
        std::cout << "Null state!" << std::endl;
        return false;
    }

    if (!m_states.contains(state)) {
        std::cout << "Unregistered state " << state->getName() << "!" << std::endl;
        return false;
    }

    return true;
}

bool ApplyingForAJob::doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) {
    switch (event) {
        case EventType::FoundAPosition:
            std::cout << "Finally found a position" << std::endl;
            return machine->transitionTo(m_nextState.lock());
        default:
            return false;
    }
}

bool InterviewState::doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) {
    switch (event) {
        case EventType::InterviewProcessing:
            std::cout << "Meeting with a hiring team" << std::endl;
            return machine->transitionTo(m_nextState.lock());
        default:
            return false;
    }
}

bool FeedbackState::doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) {
    switch (event) {
        case EventType::Rejection:
            std::cout << "Received a negative feedback..." << std::endl;
            m_currIteration = 0;
            return machine->transitionTo(m_rejectionState.lock());
        case EventType::PositiveFeedback:
            std::cout << "A hundred years have passed in waiting. Positive feedback! (" << m_currIteration << "/" << m_maxIteration << " stages passed)" << std::endl;
            return machine->transitionTo(m_nextState.lock());
        case EventType::PassedAllTheStages:
            std::cout << "Passed all the stages!!!" << std::endl;
            return machine->transitionTo(m_offerState.lock());
        default:
            return false;
    }
}

bool CryingState::doHandleEvent(const EventType& event, const std::shared_ptr<StateMachine>& machine) {
    switch (event) {
        case EventType::PullYourselfTogether:
            std::cout << "Stopped crying and ready for another turn!" << std::endl;
            return machine->transitionTo(m_nextState.lock());
        default:
            return false;
    }
}

void FeedbackState::onEnter() {
    StateBase::onEnter();
    m_timer.start(2.f);
}

void FeedbackState::update() {
    StateBase::update();
    m_timer.update();

    if (m_timer.isFinished()) {
        ++m_currIteration;

        if (m_currIteration >= m_maxIteration) {
            processEvent(EventType::PassedAllTheStages);
            return;
        }

        processEvent(EventType::PositiveFeedback);
    }
}

void FeedbackState::Timer::update() {
    if (m_isFinished) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = now - m_startTime;
    m_isFinished = std::chrono::duration<float>(elapsed).count() >= m_maxTime;
}

void FeedbackState::Timer::start(const float maxTime) {
    m_startTime = std::chrono::steady_clock::now();
    m_maxTime = maxTime;
    m_isFinished = false;
}

void FeedbackState::Timer::stop() {
    m_isFinished = true;
    m_maxTime = 0.0f;
    m_startTime = {};
}