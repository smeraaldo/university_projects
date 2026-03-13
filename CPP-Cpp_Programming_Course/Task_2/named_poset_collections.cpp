#include "named_poset_collections.h"

#include <unordered_map>
#include <map>
#include <string>
#include <bitset>
#include <climits>
#include <array>

// -D handle.
#ifndef N
    #define N 32
#endif

namespace {
    using Poset_Name = std::string;
    using Matrix = std::array<std::bitset<N>, N>;
    
    std::unordered_map<long, std::map<Poset_Name, Matrix>>& collections() {
        static std::unordered_map<long, std::map<Poset_Name, Matrix>> collections;
        return collections;
    }

    long& next_id() {
        static long next_id = 0;
        return next_id;
    }
}

// Check if name is correct.
static bool valid_name(const char *s) {
    if (!s || s[0] == '\0') return false;

    for (const unsigned char *p = (const unsigned char*)s; *p; ++p) {
        if (std::isalnum(*p) || *p == '_') continue;

        return false;
    }

    return true;
}

namespace cxx {
extern "C" {
    long npc_new_collection(void) {
        if (next_id() == LONG_MAX) return -1;

        collections().insert({next_id(), {}});
        return next_id()++;
    }

    void npc_delete_collection(long id) {
        collections().erase(id);
    }

    bool npc_new_poset(long id, char const *name) {
        if (!name) return false;
        Poset_Name poset_name(name);

        // Check if ID/name is already used or name is invalid.
        auto it_col = collections().find(id);
        if (it_col == collections().end() || !valid_name(name) || it_col->second.count(poset_name))
            return false;

        // Initialize and fill matrix.
        Matrix relations{};
        for (size_t i = 0; i < N; ++i)
            relations[i].set(i);

        it_col->second.insert({poset_name, relations});

        return true;
    }

    void npc_delete_poset(long id, char const *name) {
        if (!name) return;

        auto it_col = collections().find(id);
        if (it_col == collections().end())
            return;

        Poset_Name poset_name(name);
        it_col->second.erase(poset_name);
    }

    bool npc_copy_poset(long id, char const *name_dst, char const *name_src) {
        if (!name_dst || !name_src) return false;
        Poset_Name poset_dst_name(name_dst);
        Poset_Name poset_src_name(name_src);

        // Check if ID doesn't exist, poset_dst_name is invalid or there is no poset with name_src.
        auto it_col = collections().find(id);
        if (it_col == collections().end() || !valid_name(name_dst) ||
                    it_col->second.count(poset_src_name) == 0)
            return false;

        it_col->second[poset_dst_name] = it_col->second[poset_src_name];

        return true;
    }

    char const * npc_first_poset(long id) {
        auto it_col = collections().find(id);
        if (it_col == collections().end() || it_col->second.empty())
            return nullptr;

        return it_col->second.begin()->first.c_str();
    }

    char const * npc_next_poset(long id, char const *name) {
        if (!name) return nullptr;
        Poset_Name poset_name(name);

        auto it_col = collections().find(id);
        if (it_col == collections().end()) return nullptr;

        auto it_poset = it_col->second.find(poset_name);
        if (it_poset == it_col->second.end() || ++it_poset == it_col->second.end())
            return nullptr;

        return it_poset->first.c_str();
    }

    bool npc_add_relation(long id, char const *name, size_t x, size_t y) {
        if (!name) return false;
        Poset_Name poset_name(name);

        auto it_col = collections().find(id);
        if (it_col == collections().end()) return false;

        auto it_poset = it_col->second.find(poset_name);
        if (it_poset == it_col->second.end()) return false;

        Matrix &relations = it_poset->second;
        if (x >= N || y >= N || relations[x].test(y) || relations[y].test(x))
            return false;

        // Add (x, y) relation and close the transitive relation.
        relations[x].set(y);
        for (size_t a = 0; a < N; ++a)
            if (relations[a].test(x))
                relations[a] |= relations[y];

        return true;
    }

    bool npc_is_relation(long id, char const *name, size_t x, size_t y) {
        if (!name) return false;
        Poset_Name poset_name(name);

        auto it_col = collections().find(id);
        if (it_col == collections().end()) return false;

        auto it_poset = it_col->second.find(poset_name);
        if (it_poset == it_col->second.end()) return false;

        const Matrix &relations = it_poset->second;
        if (x >= N || y >= N || !relations[x].test(y))
            return false;

        return true;
    }

    bool npc_remove_relation(long id, char const *name, size_t x, size_t y) {
        if (!name) return false;
        Poset_Name poset_name(name);

        auto it_col = collections().find(id);
        if (it_col == collections().end()) return false;

        auto it_poset = it_col->second.find(poset_name);
        if (it_poset == it_col->second.end()) return false;

        Matrix &relations = it_poset->second;
        if (x >= N || y >= N || x == y || !relations[x].test(y))
            return false;

        // Check if there is no element z such that (x, z) and (z, y) belong to the relation.
        for (size_t z = 0; z < N; ++z) {
            if (z == x || z == y) continue;
            if (relations[x].test(z) && relations[z].test(y))
                return false;
        }

        relations[x].reset(y);
        return true;
    }

    size_t npc_size() {
        return collections().size();
    }

    size_t npc_poset_size() {
        return N;
    }

    size_t npc_collection_size(long id) {
        auto it_col = collections().find(id);
        if (it_col == collections().end()) return 0;

        return it_col->second.size();
    }
}
}