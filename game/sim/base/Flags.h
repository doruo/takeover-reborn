// Flags.h - small bit-flag helpers.
#pragma once

#include <string>
#include <vector>

namespace takeover {

    /// Bit flags in one int.
    class Flags {
    public:
        explicit Flags(int value = 0) : value_(value) {}

        static bool test(int value, int bits) { return (value & bits) != 0; }
        void set(int value) { value_ = value; }
        void clear(int bits) { value_ &= ~bits; }
        [[nodiscard]] int get() const { return value_; }
        [[nodiscard]] bool test(int bits) const { return (value_ & bits) != 0; }
        void add(int bits) { value_ |= bits; }

    private:
        int value_;
    };

    /// A set of bit numbers stored 10 per word. Used
    /// to describe which ability properties a unit has.
    class BitSet {
    public:
        static constexpr int BITS_PER_WORD = 10;

        /// The set containing only bit `bit` (bit 0 = "empty" for the original).
        explicit BitSet(int bit = 0) { init(bit); }

        void init(int bit);
        [[nodiscard]] BitSet getCopy() const;
        BitSet& unite(BitSet& other);      ///< In-place or.
        BitSet& subtract(const BitSet& other); ///< In-place and-not.
        BitSet& intersect(BitSet& other);  ///< In-place and.
        bool compare(BitSet& other);
        [[nodiscard]] bool intersects(const BitSet& other) const;
        [[nodiscard]] std::string toString() const;

    private:
        void ensureWords(std::size_t count);
        std::vector<int> words_;
    };

} // namespace takeover
