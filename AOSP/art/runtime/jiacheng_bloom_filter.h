#ifndef ART_RUNTIME_JIACHENG_BLOOM_FILTER_H_
#define ART_RUNTIME_JIACHENG_BLOOM_FILTER_H_

#include <cstdint>
#include <vector>
#include <string_view>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <algorithm>
#include <iostream>

namespace art{
namespace jiacheng {


static size_t optimal_bit_count(size_t n, double p) {
    // m = -n ln(p) / (ln 2)^2
    const double ln2 = std::log(2.0);
    double m = -(static_cast<double>(n) * std::log(p)) / (ln2 * ln2);
    return static_cast<size_t>(std::ceil(m));
}

static size_t optimal_hash_count(size_t m, size_t n) {
    // k = (m / n) * ln2
    double k = (static_cast<double>(m) / static_cast<double>(n)) * std::log(2.0);
    return std::max<size_t>(1, static_cast<size_t>(std::round(k)));
}

static inline uint64_t rotl64(uint64_t x, int r) {
    return (x << r) | (x >> (64 - r));
}

static uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static uint64_t fnv1a64(std::string_view data) {
    uint64_t hash = 14695981039346656037ULL;

    for (unsigned char c : data) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    
    return hash;
}

static std::pair<uint64_t, uint64_t> hash_pair(std::string_view key) {
    uint64_t h1 = fnv1a64(key);
    uint64_t h2 = splitmix64(h1 ^ static_cast<uint64_t>(key.size()));

    // Prevent h2 from becoming zero. The double hashing scheme will degenerate.
    h2 |= 1ULL;

    return {h1, h2};
}

static inline uint64_t nth_hash(uint64_t h1, uint64_t h2, size_t i) {
    // Kirsch-Mitzenmacher double hashing:
    // g_i(x) = h1(x) + i * h2(x)
    uint64_t h = h1 + static_cast<uint64_t>(i) * h2;
    
    // Mix it again to improve the distribution at the lower bits.
    return splitmix64(h);
}



class Layer {
public:
    explicit Layer(size_t bits_count, size_t hash_count)
        : bits_((bits_count + 63) / 64, 0),
          inserted_(0),
          bit_count_(bits_count),
          hash_count_(hash_count) {}

    void Clear() {
        std::fill(bits_.begin(), bits_.end(), 0);
        inserted_ = 0;
    }

    inline void SetBit(size_t pos) {
        bits_[pos >> 6] |= (1ULL << (pos & 63));
    }

    inline bool TestBit(size_t pos) const {
        return bits_[pos >> 6] & (1ULL << (pos & 63));
    }

    void Insert(std::string_view key) {
        auto [h1, h2] = hash_pair(key);
        
        for (size_t i = 0; i < hash_count_; ++i) {
            std::size_t pos = nth_hash(h1, h2, i) % bit_count_;
            SetBit(pos);
        }

        ++inserted_;
    }

    bool PossibleContains(std::string_view key) const {
        auto [h1, h2] = hash_pair(key);

        for (size_t i = 0; i < hash_count_; ++i) {
            size_t pos = nth_hash(h1, h2, i) % bit_count_;
            if (!TestBit(pos)) {
                return false;
            }
        }
        return true;
    }

    template <typename T>
    void InsertPod(const T& value) {
        static_assert(std::is_trivially_copyable<T>::value, 
                      "T must be trivially copyable");
        
        Insert(std::string_view(
            reinterpret_cast<const char*>(&value),
            sizeof(T)
        ));
    }

    template <typename T>
    bool PossibleContainsPod(const T& value) const {
        static_assert(std::is_trivially_copyable<T>::value,
                      "T must be trivially copyable");

        return PossibleContains(std::string_view(
            reinterpret_cast<const char*>(&value),
            sizeof(T)
        ));
    }

    size_t GetNum() const {
        return inserted_;
    }

private:
    std::vector<uint64_t> bits_;
    size_t inserted_ = 0;
    const size_t bit_count_ = 0;
    const size_t hash_count_ = 0;
};


class LayeredBloomFilter {
public:
    static constexpr size_t EXPECTED_ITEMS_FIRST_LAYER = 2'000'000;
    static constexpr double FALSE_POSITIVE_RATE = 0.01;
    static constexpr size_t LAYER_NUM = 3;
    static constexpr size_t RELATIVE_SIZE_TIMES = 2;

    static LayeredBloomFilter* Create() {
        return new LayeredBloomFilter();
    }

    template <typename T>
    void Insert(const T& key) {
        for (size_t i = 0; i < layers_.size(); ++i) {
            Layer& layer = layers_[i];
            if (!layer.PossibleContainsPod(key)) {
                layer.InsertPod(key);
                return;
            }
        }
    }

    template <typename T>
    bool PossibleContains(const T& key, const size_t layer_i) {
        Layer& layer = layers_[layer_i];
        return layer.PossibleContainsPod(key);
    }

    void Clear() {
        for (size_t i = 0; i < LAYER_NUM; ++i) {
            layers_[i].Clear();
        }
    }

    std::string Debug() const {
        std::ostringstream ss;
        for (size_t i = 0; i < layers_.size(); ++i) {
            ss << "Layer[" << i << "]: "
               << "Inserted=" << layers_[i].GetNum();
            if (i != layers_.size() - 1) ss << " | ";
        }
        return ss.str();
    }

private:
    explicit LayeredBloomFilter() {
        layers_.reserve(LAYER_NUM);

        size_t expected_itmes = EXPECTED_ITEMS_FIRST_LAYER;
        for (size_t layer_i = 0; layer_i < LAYER_NUM; ++layer_i) {
            size_t bit_count = optimal_bit_count(
                expected_itmes,
                FALSE_POSITIVE_RATE
            );

            size_t hash_count = optimal_hash_count(
                bit_count,
                expected_itmes
            );

            LOG(INFO) << "jiacheng LayeredBloomFilter()"
                      << " layer_i= " << layer_i
                      << " bit_count= " << bit_count
                      << " hash_count= " << hash_count;

            layers_.emplace_back(bit_count, hash_count);
            expected_itmes /= RELATIVE_SIZE_TIMES;
        }
    }


    std::vector<Layer> layers_;
};

} // namespace jiacheng
} // namespace art

#endif