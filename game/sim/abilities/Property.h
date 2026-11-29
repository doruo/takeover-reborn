// Property.h - timed modifiers attached to a unit.
//
//   IProperty          interface of a modifier
//   Property           base with a unique id, a name and a "finished" flag
//   PropertyContainer  owns the properties of one unit, updates them and
//                      removes the finished ones. A property may veto the
//                      addition of another (poison immunity...) or alter it
//                      (shield wall reduces arrows)
//   BoundedValue       an int with a base value, a current value and
//                      bounds
#pragma once

#include "game/sim/base/BaseObject.h"

#include <map>
#include <memory>
#include <string>

namespace takeover {

    class IProperty {
    public:
        virtual ~IProperty() = default;
        virtual void updateProperty(double dt) = 0; ///< update
        virtual void finish() = 0;
        virtual void onPropertyRemoved(IProperty& removed) = 0;

        /// Called for every property already present when `added` arrives (and
        /// the other way round). Returning true vetoes the addition.
        virtual bool makeAddPropertyCollision(IProperty& added) = 0;
        [[nodiscard]] virtual bool isFinished() const = 0;
        [[nodiscard]] virtual int getPropertyId() const = 0;
        [[nodiscard]] virtual const std::string& getName() const = 0;
        virtual void disposeProperty() = 0;
    };

    class Property : public BaseObject, public IProperty {
    public:
        explicit Property(std::string name = "");

        void updateProperty(double dt) override { update(dt); }
        void finish() override { finished_ = true; }
        void onPropertyRemoved(IProperty&) override {}
        bool makeAddPropertyCollision(IProperty&) override { return false; }
        [[nodiscard]] bool isFinished() const override { return finished_; }
        [[nodiscard]] int getPropertyId() const override { return propertyId_; }
        [[nodiscard]] const std::string& getName() const override { return name_; }
        void disposeProperty() override { dispose(); }

    protected:
        int propertyId_;
        std::string name_;
        bool finished_ = false;

    private:
        static inline int nextPropertyId_ = 0;
    };

    class PropertyContainer : public BaseObject {
    public:
        PropertyContainer() = default;

        virtual void removeProperty(std::shared_ptr<IProperty> property);
        virtual bool addProperty(std::shared_ptr<IProperty> property);

        /// In id order (the original iterated an IntMap).
        [[nodiscard]] const std::map<int, std::shared_ptr<IProperty>>& properties() const { return properties_; }

        void customUpdate(double dt) override;
        void customDispose() override;

    protected:
        std::map<int, std::shared_ptr<IProperty>> properties_;
    };

    class BoundedValue {
    public:
        BoundedValue(std::string name = "", int base = 0, int min = 0, int max = 1, int value = 0)
            : name_(std::move(name)), base_(base), min_(min), max_(max) {
            setValue(value);
        }

        static int min(int a, int b) { return a > b ? b : a; }
        static int max(int a, int b) { return a < b ? b : a; }

        void setValue(int v) { value_ = clamp(v); }
        void setMin(int v) { min_ = v, setValue(value_); }
        void setMax(int v) { max_ = v, setValue(value_); }
        void setBase(int v) { base_ = clamp(v); }
        void reset() { value_ = base_; }
        void add(int v) { setValue(value_ + v); }
        void addBase(int v) { setBase(base_ + v); }
        [[nodiscard]] int getValue() const { return value_; }
        [[nodiscard]] int getBase() const { return base_; }
        [[nodiscard]] int getMin() const { return min_; }
        [[nodiscard]] int getMax() const { return max_; }
        [[nodiscard]] const std::string& getName() const { return name_; }

    private:
        [[nodiscard]] int clamp(int v) const {
            const int low = v < min_ ? min_ : v;
            return low > max_ ? max_ : low;
        }

        std::string name_;
        int value_ = 0;
        int base_;
        int min_;
        int max_;
    };

} // namespace takeover
