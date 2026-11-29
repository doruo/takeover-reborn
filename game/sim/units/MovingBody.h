// MovingBody.h - a point with a velocity, and the pushes soldiers give
// each other to stay apart.
#pragma once

#include "game/sim/base/BaseObject.h"
#include "game/sim/base/Point2D.h"

namespace takeover {

    class MovingBody : public BaseObject {
    public:
        void setX(double x) { x_ = x; }
        void setY(double y) { y_ = y; }
        [[nodiscard]] double getX() const { return x_; }
        [[nodiscard]] double getY() const { return y_; }
        void moveTo(double x, double y) { setX(x), setY(y); }
        void resetVelocity() { vx_ = vy_ = 0; }
        [[nodiscard]] double distanceSquaredTo(const MovingBody& other) const;
        [[nodiscard]] bool isAt(const Point2D& p) const { return x_ == p.x && y_ == p.y; }
        /// Moves by the velocity.
        void applyVelocity();
        void addVelocity(double dx, double dy) { vx_ += dx, vy_ += dy; }
        /// Pushed away from a point when closer than `radius`.
        bool pushAwayFrom(const Point2D& point, double radius, double force);

        /// Pushes `other` away when closer than `radius`.
        bool pushAway(MovingBody& other, double radius, double force);

        /// Pulls `other` closer when farther than `radius`.
        bool pullCloser(MovingBody& other, double radius, double force);

    protected:
        double y_ = 0;
        double x_ = 0;
        double vy_ = 0;
        double vx_ = 0;
    };

} // namespace takeover
