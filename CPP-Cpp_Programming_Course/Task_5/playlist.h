#ifndef PLAYLIST_H
#define PLAYLIST_H

#include <map>
#include <list>
#include <memory>
#include <stdexcept>
#include <utility>
#include <cstddef>
#include <iterator>

namespace cxx {

template <typename T, typename P>
class playlist {
private:
    // Forward declare PlayNode because TrackInfo needs iterator to PlayNode.
    struct PlayNode;

    struct TrackInfo {
        std::size_t count = 0;
        std::list<typename std::list<PlayNode>::iterator> occurrences;
    };

    struct PlayNode {
        // Points into counts.
        typename std::map<T, TrackInfo>::iterator track_it;

        // Points into track_it->second.occurrences.
        typename std::list<typename std::list<PlayNode>::iterator>::iterator occ_it;

        P params;
    };

    struct Data {
        // Sequence with repetitions.
        std::list<PlayNode> plays;

        // Unique tracks -> info.
        std::map<T, TrackInfo> counts;
    };

    std::shared_ptr<Data> data;

    void ensure_unique() {
        if (!data) {
            data = std::make_shared<Data>();
            return;
        }
        if (data.use_count() == 1)
            return;

        auto old = data;
        auto nd = std::make_shared<Data>();

        // Copy tracks (keys + counts).
        for (const auto& pr : old->counts) {
            nd->counts.emplace(pr.first, TrackInfo{pr.second.count, {}});
        }

        // Rebuild plays and occurrences.
        for (const auto& play : old->plays) {
            const T& key = play.track_it->first;
            auto it_new = nd->counts.find(key);

            nd->plays.push_back(PlayNode{it_new, {}, play.params});
            auto new_play_it = std::prev(nd->plays.end());

            it_new->second.occurrences.push_back(new_play_it);
            new_play_it->occ_it = std::prev(it_new->second.occurrences.end());
        }

        data = std::move(nd);
    }

public:
    // Iterators.

    class play_iterator {
        friend class playlist;
        Data* data_ptr = nullptr; // non-owning raw pointer
        typename std::list<PlayNode>::iterator it;

        play_iterator(Data* d, typename std::list<PlayNode>::iterator i)
            : data_ptr(d), it(i) {}

    public:
        play_iterator() = default;
        play_iterator& operator++() { ++it; return *this; }
        play_iterator operator++(int) { auto tmp = *this; ++(*this); return tmp; }

        bool operator==(const play_iterator& other) const {
            return data_ptr == other.data_ptr && it == other.it;
        }
        bool operator!=(const play_iterator& other) const { return !(*this == other); }
    };

    class sorted_iterator {
        friend class playlist;
        Data* data_ptr = nullptr; // non-owning
        typename std::map<T, TrackInfo>::const_iterator it;

        sorted_iterator(Data* d, typename std::map<T, TrackInfo>::const_iterator i)
            : data_ptr(d), it(i) {}

    public:
        sorted_iterator() = default;
        sorted_iterator& operator++() { ++it; return *this; }
        sorted_iterator operator++(int) { auto tmp = *this; ++(*this); return tmp; }

        bool operator==(const sorted_iterator& other) const {
            return data_ptr == other.data_ptr && it == other.it;
        }
        bool operator!=(const sorted_iterator& other) const { return !(*this == other); }
    };

    // Constructors.

    playlist() : data(std::make_shared<Data>()) {}
    playlist(const playlist&) = default; // shared_ptr copy -> O(1), noexcept by default.
    playlist(playlist&& other) noexcept : data(std::move(other.data)) {
        other.data = std::make_shared<Data>();
    }

    playlist& operator=(playlist other) {
        data.swap(other.data);
        return *this;
    }

    // Basic.

    std::size_t size() const noexcept {
        return data->plays.size();
    }

    void clear() {
        ensure_unique();
        data->plays.clear();
        data->counts.clear();
    }

    // Modifiers.

    void push_back(const T& track, const P& params) {
        ensure_unique();

        // 'inserted' tells whether the key was actually added to the map.
        auto [it, inserted] = data->counts.try_emplace(track, TrackInfo{});

        try {
            // This may throw if copying 'params' or allocating memory fails.
            data->plays.emplace_back(PlayNode{it, {}, params});
            auto play_it = std::prev(data->plays.end());

            // Adding to 'occurrences' may also throw due to allocation.
            it->second.occurrences.push_back(play_it);
            play_it->occ_it = std::prev(it->second.occurrences.end());

            ++(it->second.count);
        } catch (...) {
            // If a play node was appended, remove it.
            if (!data->plays.empty()) {
                auto last = std::prev(data->plays.end());
                if (last->track_it == it)
                    data->plays.pop_back();
            }

            // If the track entry was newly inserted and no valid play remains,
            // remove the map entry as well.
            if (inserted) {
                data->counts.erase(it);
            }

            // Rethrow the original exception.
            throw;
        }
    }

    void pop_front() {
        if (data->plays.empty())
            throw std::out_of_range("pop_front, playlist empty");

        ensure_unique();
        auto play_it = data->plays.begin();
        auto map_it = play_it->track_it;

        // Remove occurrence from track's list.
        map_it->second.occurrences.erase(play_it->occ_it); // O(1)

        // Erase key from map -> O(log n) worst-case when last occurrence removed.
        if (--(map_it->second.count) == 0) {
            data->counts.erase(map_it);
        }

        data->plays.pop_front(); // O(1)
    }

    void remove(const T& track) {
        auto it = data->counts.find(track);
        if (it == data->counts.end())
            throw std::invalid_argument("remove, unknown track");

        ensure_unique();

        // Find again in unique data.
        auto map_it = data->counts.find(track);
        if (map_it == data->counts.end())
            throw std::invalid_argument("remove, unknown track");

        // Iterate over occurrences (list of iterators to plays) and erase nodes.
        for (auto play_it : map_it->second.occurrences) { // O(k*log n)
            data->plays.erase(play_it); 
        }

        // Finally remove track from map.
        data->counts.erase(map_it); // O(log n)
    }

    // Access.

    std::pair<const T&, const P&> front() const {
        if (data->plays.empty())
            throw std::out_of_range("front, playlist empty");
        const auto& n = data->plays.front();
        return {n.track_it->first, n.params};
    }

    std::pair<const T&, const P&> play(const play_iterator& it) const {
        return {it.it->track_it->first, it.it->params};
    }

    std::pair<const T&, std::size_t> pay(const sorted_iterator& it) const {
        return {it.it->first, it.it->second.count};
    }

    P& params(play_iterator& it) {
        if (data.use_count() != 1) {
            // Save the key.
            const T& key = it.it->track_it->first;
            auto& occ = it.it->track_it->second.occurrences;
            std::size_t occ_index = std::distance(occ.begin(), it.it->occ_it);

            ensure_unique();

            // Find key in the new data.
            auto map_it = data->counts.find(key);
            auto occ_it = map_it->second.occurrences.begin();
            std::advance(occ_it, occ_index);

            it.it = *occ_it;
            it.data_ptr = data.get();
        }

        return it.it->params;
    }

    const P& params(const play_iterator& it) const {
        return it.it->params;
    }

    // Iterators.

    play_iterator play_begin() const {
        return play_iterator(data.get(), data->plays.begin());
    }

    play_iterator play_end() const {
        return play_iterator(data.get(), data->plays.end());
    }

    sorted_iterator sorted_begin() const {
        return sorted_iterator(data.get(), data->counts.begin());
    }

    sorted_iterator sorted_end() const {
        return sorted_iterator(data.get(), data->counts.end());
    }
};

} // namespace cxx

#endif
