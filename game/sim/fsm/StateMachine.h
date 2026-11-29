// StateMachine.h - a small table-driven state machine.
//
// States are objects with a unique number. Events are objects compared by
// identity. A transition says "in state S, event E leads to state T and runs
// action A". Strongholds use it to go Active -> Ruined -> Rebuilding -> Active.
//
//     StateMachine fsm(idle);
//     fsm.addTransition(FsmTransition(idle, &EV_GO, moving, std::make_shared<CallbackAction>([&] { start(); })));
//     fsm.handleEvent(EV_GO);  // runs start(), now in `moving`
#pragma once

#include "game/sim/base/BaseObject.h"

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace takeover {

    /// An event of the machine. Events are compared by identity.
    class FsmEvent {
    public:
        virtual ~FsmEvent() = default;
        [[nodiscard]] bool compare(const FsmEvent& other) const { return this == &other; }
    };

    /// An event with a priority: when several happen in the same frame, the
    /// strongest wins.
    class PriorityEvent : public FsmEvent {
    public:
        explicit PriorityEvent(int eventPriority = 0) : priority(eventPriority) {}
        /// 1 if this one is stronger than `other`, -1 if weaker, else 0.
        [[nodiscard]] int comparePriority(const PriorityEvent& other) const {
            return priority > other.priority ? 1 : priority < other.priority ? -1 : 0;
        }

        [[nodiscard]] std::string toString() const { return "KnodeEvent: priority " + std::to_string(priority); }

        int priority;
    };

    /// A state. Every state created gets the next number.
    class FsmState : public BaseObject {
    public:
        FsmState() : number_(nextNumber_++) {}
        /// Restarts the numbering.
        static void resetCounter() { nextNumber_ = 0; }

        virtual void onEnter() {}
        virtual void onLeave() {}
        [[nodiscard]] int getNumber() const { return number_; }
        [[nodiscard]] bool compare(const FsmState& other) const { return number_ == other.number_; }

    private:
        static inline int nextNumber_ = 0;
        int number_;
    };

    class FsmTransition;

    /// What a transition does.
    class FsmAction {
    public:
        virtual ~FsmAction() = default;
        virtual void action(FsmTransition& transition) = 0;
    };

    /// Calls a function.
    class CallbackAction : public FsmAction {
    public:
        explicit CallbackAction(std::function<void()> callback) : callback_(std::move(callback)) {}
        void action(FsmTransition&) override { callback_(); }

    private:
        std::function<void()> callback_;
    };

    /// Does nothing.
    class NoAction : public FsmAction {
    public:
        void action(FsmTransition&) override {}
    };

    /// From `from`, `event` leads to `to` running `action`.
    class FsmTransition {
    public:
        FsmTransition(std::shared_ptr<FsmState> from, const FsmEvent* event, std::shared_ptr<FsmState> to,
                   std::shared_ptr<FsmAction> action)
            : from_(std::move(from)), event_(event), to_(std::move(to)), action_(std::move(action)) {}

        [[nodiscard]] const std::shared_ptr<FsmState>& getTo() const { return to_; }
        [[nodiscard]] const std::shared_ptr<FsmState>& getFrom() const { return from_; }
        [[nodiscard]] const FsmEvent* getEvent() const { return event_; }
        [[nodiscard]] FsmAction* getAction() const { return action_.get(); }
        void run() { action_->action(*this); }
        [[nodiscard]] bool matches(const FsmEvent& event) const { return event_->compare(event); }

    private:
        std::shared_ptr<FsmState> from_;
        const FsmEvent* event_;
        std::shared_ptr<FsmState> to_;
        std::shared_ptr<FsmAction> action_;
    };

    /// The machine.
    class StateMachine {
    public:
        explicit StateMachine(std::shared_ptr<FsmState> initial) : state_(std::move(initial)) {}

        /// Runs the first transition of the current state matching `event`.
        /// Returns false when there is none.
        bool handleEvent(const FsmEvent& event);
        [[nodiscard]] FsmState* getState() const { return state_.get(); }
        /// Switches state, calling onLeave/onEnter.
        void changeState(const std::shared_ptr<FsmState>& state);
        void addTransition(FsmTransition transition);
        void dispose();

    private:
        std::map<int, std::vector<FsmTransition>> transitions_; ///< By source state number.
        std::shared_ptr<FsmState> state_;
    };

} // namespace takeover
