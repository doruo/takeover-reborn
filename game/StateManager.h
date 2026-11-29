// StateManager.h - a stack of game states.
//
// The top state is the active one. Pushing a *modal* state pauses every
// state below it. Popping resumes them down to the first modal one. Every
// state that isn't paused is updated, from the top of the stack down. A
// state leaves the stack by being disposed, from anywhere.
#pragma once

#include "engine/core/Disposable.h"

#include <memory>
#include <vector>

namespace takeover {

    class GameState : public kiln::UpdatableObject {
    public:
        [[nodiscard]] bool modal() const { return modal_; }

    private:
        friend class StateManager;
        bool modal_ = false;
    };

    class StateManager : public kiln::UpdatableObject {
    public:
        StateManager() = default;

        [[nodiscard]] GameState* topState() const;

        /// The state just below the top.
        [[nodiscard]] GameState* stateBelowTop() const;

        void update(double timeElapsed) override;

        virtual void pushState(std::shared_ptr<GameState> state, bool modal = true);

        /// Disposes the top state and resumes the ones below it, down to the
        /// first modal one.
        std::shared_ptr<GameState> popState();

        /// Disposes every state.
        void clear();

        /// Replaces the whole stack with `state`.
        void setState(std::shared_ptr<GameState> state);

    protected:
        void customDispose() override;

    private:
        void onStateDisposed(kiln::Disposable* state);

        std::vector<std::shared_ptr<GameState>> states_;
        int updateIndex_ = 0;
        bool updating_ = false;
    };

} // namespace takeover
