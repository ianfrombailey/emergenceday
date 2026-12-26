// port (vita): sets of numbers shared by many owners. the placed copies of one part of a level were all looked at by the
// same eye points, so a few sets serve thousands of copies. set 0 is the empty one
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace port {

class LookedSets {
public:
    LookedSets() { Clear(); }
    void Clear()
    {
        Sets.assign(1, {});
        Free.clear();
        Moved.clear();
        Last = ~0u;
    }
    bool Has(uint32_t set, uint32_t number) const
    {
        const std::vector<uint8_t>& bits = Sets[set].Bits;
        return number / 8 < bits.size() && (bits[number / 8] >> (number % 8) & 1);
    }
    // the set an owner has once the number is in it: the owner gives up the old one. owners of one set that take the same
    // number one after the other share the new one too
    uint32_t With(uint32_t set, uint32_t number)
    {
        if (Has(set, number))
            return set;
        if (number != Last) {
            Moved.clear();
            Last = number;
        }
        const auto known = Moved.find(set);
        uint32_t to;
        if (known != Moved.end() && Has(known->second, number) && Sets[known->second].Owners) {
            to = known->second;
        } else {
            std::vector<uint8_t> bits = Sets[set].Bits;
            if (bits.size() <= number / 8)
                bits.resize(number / 8 + 1, 0);
            bits[number / 8] |= uint8_t(1u << (number % 8));
            to = Add(std::move(bits));
            Moved[set] = to;
        }
        Sets[to].Owners++;
        Leave(set);
        return to;
    }
    // a set taken from a file, without owners yet
    uint32_t Add(std::vector<uint8_t> bits)
    {
        uint32_t at;
        if (Free.empty()) {
            at = uint32_t(Sets.size());
            Sets.push_back({});
        } else {
            at = Free.back();
            Free.pop_back();
        }
        Sets[at].Bits = std::move(bits);
        Sets[at].Owners = 0;
        return at;
    }
    void Join(uint32_t set) { Sets[set].Owners++; }
    void Leave(uint32_t set)
    {
        if (!set || --Sets[set].Owners)
            return;
        std::vector<uint8_t>().swap(Sets[set].Bits);
        Free.push_back(set);
        // (its number may stand for another set from now on)
        Moved.erase(set);
    }
    // the set that holds what either holds
    uint32_t Union(uint32_t a, uint32_t b)
    {
        std::vector<uint8_t> bits = Sets[a].Bits;
        const std::vector<uint8_t>& other = Sets[b].Bits;
        if (bits.size() < other.size())
            bits.resize(other.size(), 0);
        for (size_t i = 0; i < other.size(); i++)
            bits[i] |= other[i];
        return Add(std::move(bits));
    }
    const std::vector<uint8_t>& Bits(uint32_t set) const { return Sets[set].Bits; }
    uint32_t Count() const { return uint32_t(Sets.size()); }

private:
    struct Set {
        std::vector<uint8_t> Bits;
        uint32_t Owners = 0;
    };
    std::vector<Set> Sets;
    std::vector<uint32_t> Free;
    std::unordered_map<uint32_t, uint32_t> Moved; // for the number last taken: the set before and after
    uint32_t Last = ~0u;
};

}
