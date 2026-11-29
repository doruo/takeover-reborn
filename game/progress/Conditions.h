// Conditions.h - numbers that badges watch, and conditions on them.
//
//   Metric             a named number with an update rule (keep the last,
//                      the max or the min value written)
//   MetricCondition    "metric >= 8"
//   LogicalCondition   and/or of other conditions
//   Achievement        becomes unlocked, once, when its condition holds
#pragma once

#include "engine/core/Disposable.h"

#include <memory>
#include <string>
#include <vector>

namespace takeover {

    /// How a Metric merges a new value.
    enum class MetricMode { Last, Max, Min };

    class Metric : public kiln::Disposable {
    public:
        explicit Metric(std::string key = "", MetricMode mode = MetricMode::Last) : key_(std::move(key)), mode_(mode) {}

        /// Dispatched with (metric, key) when the value changes.
        kiln::Signal<Metric*, const std::string&> signalChanged;

        [[nodiscard]] double value() const { return value_; }
        void setValue(double value);
        [[nodiscard]] double previousValue() const { return previous_; }
        [[nodiscard]] const std::string& key() const { return key_; }
        [[nodiscard]] MetricMode mode() const { return mode_; }
        void setMode(MetricMode mode) { mode_ = mode; }
        void reset() { value_ = previous_ = 0; }
        /// Re-sends the current value.
        void touch();

    protected:
        void customDispose() override;

    private:
        std::string key_;
        MetricMode mode_;
        double value_ = 0;
        double previous_ = 0;
    };

    class Condition : public kiln::Disposable {
    public:
        [[nodiscard]] bool fulfilled() const { return fulfilled_; }
        kiln::Signal<Condition*> signalChanged;

    protected:
        void setFulfilled(bool value);
        void customDispose() override;
        bool fulfilled_ = false;
    };

    enum class Comparison { Equal, NotEqual, Less, LessOrEqual, Greater, GreaterOrEqual };

    class MetricCondition : public Condition {
    public:
        MetricCondition(std::shared_ptr<Metric> metric, Comparison comparison, double constant);
        [[nodiscard]] Metric* metric() const { return metric_.get(); }
        [[nodiscard]] double constant() const { return constant_; }

    private:
        void evaluate();
        void onMetricChanged(Metric*, const std::string&);
        std::shared_ptr<Metric> metric_;
        Comparison comparison_;
        double constant_;
    };

    enum class LogicalOperator { And, Or };

    class LogicalCondition : public Condition {
    public:
        LogicalCondition(LogicalOperator op, std::vector<std::shared_ptr<Condition>> operands);

    private:
        void evaluate();
        void onOperandChanged(Condition*) { evaluate(); }
        LogicalOperator op_;
        std::vector<std::shared_ptr<Condition>> operands_;
    };

    /// A condition that latches: once fulfilled it stays unlocked until reset.
    class Achievement : public Condition {
    public:
        explicit Achievement(std::shared_ptr<Condition> condition, bool manualVerify = false);

        kiln::Signal<Achievement*> signalUnlocked;
        [[nodiscard]] Condition* condition() const { return condition_.get(); }

        void verify();
        void reset();
        void unlock();
        void setUnlockedSilently() { fulfilled_ = true; }

    protected:
        void customDispose() override;

    private:
        void onConditionChanged(Condition*) { verify(); }
        std::shared_ptr<Condition> condition_;
        bool manualVerify_;
    };

} // namespace takeover
