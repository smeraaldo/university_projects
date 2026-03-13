#ifndef FRUIT_PICKING_H
#define FRUIT_PICKING_H

#include <iostream>
#include <deque>
#include <string>
#include <unordered_map>
#include <tuple>
#include <compare>
#include <vector>
#include <algorithm>
#include <string_view>
#include <initializer_list>
#include <stdexcept>

// Enum for a taste atribute of a fruit.
enum class Taste
{
    SWEET,
    SOUR
};

// Enum for a size atribute of a fruit.
enum class Size
{
    LARGE,
    MEDIUM,
    SMALL
};

// Enum for a quality atribute of a fruit.
enum class Quality
{
    HEALTHY,
    ROTTEN,
    WORMY,
};

class Fruit
{
private:
    Taste taste_;
    Size size_;
    Quality quality_;

public:
    explicit constexpr Fruit(Taste t, Size s, Quality q) : taste_(t), size_(s), quality_(q) {}

    constexpr Fruit(const Fruit &) = default;
    constexpr Fruit(Fruit &&) = default;

    constexpr Taste taste() const { return taste_; }
    constexpr Size size() const { return size_; }
    constexpr Quality quality() const { return quality_; }

    // Tuple constructor.
    explicit constexpr Fruit(const std::tuple<Taste, Size, Quality> &t)
        : taste_(std::get<0>(t)),
            size_(std::get<1>(t)),
            quality_(std::get<2>(t)) {}

    // To tuple operator.
    explicit constexpr operator std::tuple<Taste, Size, Quality>() const
    {
        return std::make_tuple(taste_, size_, quality_);
    }

    constexpr Fruit &operator=(const Fruit &) = default;
    constexpr Fruit &operator=(Fruit &&) = default;

    // Method for changing fruit's quality atribute to rotten if it's healthy.
    constexpr Fruit &go_rotten()
    {
        if (quality_ == Quality::HEALTHY)
        {
            quality_ = Quality::ROTTEN;
        }

        return *this;
    }

    // Method for changing fruit's quality atribute to wormy if it's healthy.
    constexpr Fruit &become_worm_infested()
    {
        if (quality_ == Quality::HEALTHY)
        {
            quality_ = Quality::WORMY;
        }

        return *this;
    }

    constexpr bool operator==(const Fruit &other) const
    {
        return taste_ == other.taste_ && size_ == other.size_ && quality_ == other.quality_;
    }

    friend std::ostream &operator<<(std::ostream &os, const Fruit &f)
    {
        using namespace std::string_view_literals;

        constexpr std::string_view taste_names[] = { "słodki"sv, "kwaśny"sv };
        constexpr std::string_view size_names[] = { "duży"sv, "średni"sv, "mały"sv };
        constexpr std::string_view quality_names[] = { "zdrowy"sv, "nadgniły"sv, "robaczywy"sv };

        os << '['
            << taste_names[static_cast<int>(f.taste())] << ' '
            << size_names[static_cast<int>(f.size())] << ' '
            << quality_names[static_cast<int>(f.quality())] << ']';

        return os;
    }
};

inline constexpr Fruit YUMMY_ONE{Taste::SWEET, Size::LARGE, Quality::HEALTHY};
inline constexpr Fruit ROTTY_ONE{Taste::SOUR, Size::SMALL, Quality::ROTTEN};

class Picker
{
private:
    std::string name_;
    std::deque<Fruit> fruits_;

    std::unordered_map<Taste, size_t> taste_count;
    std::unordered_map<Size, size_t> size_count;
    std::unordered_map<Quality, size_t> quality_count;

    void add_counts(const Fruit& f) {
        ++taste_count[f.taste()];
        ++size_count[f.size()];
        ++quality_count[f.quality()];
    }

    void sub_counts(const Fruit& f) {
        --taste_count[f.taste()];
        --size_count[f.size()];
        --quality_count[f.quality()];
    }

public:
    // String view constructor.
    Picker(std::string_view name = "") 
        : name_(name.empty() ? "Anonim" : std::string(name)) {}

    Picker(const Picker &) = default;
    Picker(Picker &&) = default;
    Picker &operator=(const Picker &) = default;
    Picker &operator=(Picker &&) = default;

    const std::string &get_name() const { return name_; }

    // A += operator for adding fruit to Picker.
    Picker &operator+=(Fruit f)
    {
        if (!fruits_.empty()) {
            Fruit& last = fruits_.back();

            if (f.quality() == Quality::HEALTHY && last.quality() == Quality::ROTTEN) {
                f.go_rotten();
            }
            else if (f.quality() == Quality::ROTTEN && last.quality() == Quality::HEALTHY) {
                last.go_rotten();

                --quality_count[Quality::HEALTHY];
                ++quality_count[Quality::ROTTEN];
            }
            else if (f.quality() == Quality::WORMY) {
                for (auto& fruit : fruits_) {
                    if (fruit.quality() == Quality::HEALTHY && fruit.taste() == Taste::SWEET) {
                        fruit.become_worm_infested();

                        --quality_count[Quality::HEALTHY];
                        ++quality_count[Quality::WORMY];
                    }
                }
            }
        }

        fruits_.push_back(std::move(f));
        add_counts(f);

        return *this;
    }

    // Takes the first fruit from another picker.
    Picker &operator+=(Picker &other)
    {
        if (!other.fruits_.empty() && this != &other) {
            Fruit f = std::move(other.fruits_.front());
            other.fruits_.pop_front();

            *this += std::move(f);
            other.sub_counts(f);
        }

        return *this;
    }

    // Gives the first fruit to another picker.
    Picker &operator-=(Picker &other)
    {
        if (!fruits_.empty() && this != &other) {
            Fruit f = std::move(fruits_.front());
            fruits_.pop_front();

            other += std::move(f);
            sub_counts(f);
        }

        return *this;
    }

    size_t count_fruits() const
    { 
        return fruits_.size(); 
    }

    size_t count_taste(Taste t) const
    {
        return taste_count.contains(t) ? taste_count.at(t) : 0;
    }

    size_t count_size(Size s) const
    {
        return size_count.contains(s) ? size_count.at(s) : 0;
    }

    size_t count_quality(Quality q) const
    {
        return quality_count.contains(q) ? quality_count.at(q) : 0;
    }

    std::strong_ordering operator<=>(const Picker &other) const
    {
        if (other.count_quality(Quality::HEALTHY) != count_quality(Quality::HEALTHY))
        {
            return other.count_quality(Quality::HEALTHY) <=> count_quality(Quality::HEALTHY);
        }
        if (other.count_taste(Taste::SWEET) != count_taste(Taste::SWEET))
        {
            return other.count_taste(Taste::SWEET) <=> count_taste(Taste::SWEET);
        }
        if (other.count_size(Size::LARGE) != count_size(Size::LARGE))
        {
            return other.count_size(Size::LARGE) <=> count_size(Size::LARGE);
        }
        if (other.count_size(Size::MEDIUM) != count_size(Size::MEDIUM))
        {
            return other.count_size(Size::MEDIUM) <=> count_size(Size::MEDIUM);
        }
        if (other.count_size(Size::SMALL) != count_size(Size::SMALL))
        {
            return other.count_size(Size::SMALL) <=> count_size(Size::SMALL);
        }
        return other.count_fruits() <=> count_fruits();
    }

    bool operator==(const Picker &other) const
    {
        return name_ == other.name_ && fruits_ == other.fruits_;
    }

    friend std::ostream &operator<<(std::ostream &os, const Picker &p)
    {
        os << p.name_ << ":";
        if (!p.fruits_.empty())
        {
            os << '\n';
            for (auto it = p.fruits_.cbegin(); it != p.fruits_.cend(); ++it)
            {
                os << '\t' << *it;
                if (std::next(it) != p.fruits_.cend())
                    os << '\n';
            }
        }

        return os;
    }
};

class Ranking
{
private:
    std::vector<Picker> pickers_;

public:
    Ranking() = default;

    Ranking(std::initializer_list<Picker> pickers) : pickers_(pickers)
    {
        std::stable_sort(pickers_.begin(), pickers_.end(), std::less<>());
    }

    Ranking(const Ranking &) = default;
    Ranking(Ranking &&) = default;
    Ranking &operator=(const Ranking &) = default;
    Ranking &operator=(Ranking &&) = default;

    // Adds picker to the ranking. 
    Ranking &operator+=(Picker picker)
    {
        auto it = std::upper_bound(pickers_.begin(), pickers_.end(), picker, std::less<>());
        pickers_.insert(it, std::move(picker));

        return *this;
    }

    // Removes the highest-ranked picker equal to the given picker.
    Ranking &operator-=(Picker picker)
    {
        for (auto it = pickers_.begin(); it != pickers_.end(); ++it)
        {
            if (*it == picker)
            {
                pickers_.erase(it);
                return *this;
            }
        }

        return *this;
    }

    // Combines ranking with another ranking.
    Ranking &operator+=(const Ranking &other)
    {
        pickers_.reserve(pickers_.size() + other.pickers_.size());
        pickers_.insert(pickers_.end(), other.pickers_.begin(), other.pickers_.end());
        std::stable_sort(pickers_.begin(), pickers_.end(), std::less<>());

        return *this;
    }

    // Combines ranking with temporary (movable) ranking.
    Ranking &operator+=(Ranking &&other)
    {
        if (this == &other)
            return *this;

        pickers_.reserve(pickers_.size() + other.pickers_.size());
        pickers_.insert(
            pickers_.end(),
            std::make_move_iterator(other.pickers_.begin()),
            std::make_move_iterator(other.pickers_.end()));
        std::stable_sort(pickers_.begin(), pickers_.end(), std::less<>());

        return *this;
    }

    // Returns a new ranking combining two rankings.
    Ranking operator+(const Ranking& other) const {
        Ranking result = *this;
        result += other;

        return result;
    }

    // Access picker at a given position.
    const Picker &operator[](std::size_t index) const
    {
        if (pickers_.empty())
            throw std::out_of_range("Ranking is empty");
        if (index >= pickers_.size())
            return pickers_.back();

        return pickers_[index];
    }

    size_t count_pickers() const { return pickers_.size(); }

    // Stream output for a ranking object.
    friend std::ostream &operator<<(std::ostream &os, const Ranking &r)
    {
        for (const auto &p : r.pickers_)
        {
            os << p << '\n';
        }

        return os;
    }
};

#endif // FRUIT_PICKING_H