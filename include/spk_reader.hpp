#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

namespace jpl {

using vector3 = std::array<double, 3>;

struct state_vector {
    vector3 position{};
    vector3 velocity{};
};

struct segment_info {
    double start, stop;
    int target, center, frame, type;
    uint32_t first, last;
};

class coverage_error : public std::runtime_error {
public:
    const int target;
    const double epoch;
    coverage_error(int target, double epoch);
};

class spk_kernel {
    static constexpr size_t CACHE_PAGE_SIZE = 65536;
    static constexpr size_t CACHE_PAGE_COUNT = 8;
    struct page {
        size_t offset = std::numeric_limits<size_t>::max();
        std::array<unsigned char, CACHE_PAGE_SIZE> data{};
    };

    std::vector<unsigned char> bytes_;
    size_t size_ = 0;
    bool little_endian_ = true;
    mutable std::ifstream disk_;
    mutable std::vector<page> pages_;
    mutable std::mutex io_mutex_;
    mutable size_t next_page_ = 0;
    std::vector<segment_info> segments_;

    void read_at(size_t offset, unsigned char* destination, size_t length) const;
    uint64_t read_integer(size_t offset, int length) const;
    int32_t read_i32(size_t offset) const;
    double read_f64(size_t offset) const;
    double read_word(uint64_t address) const;
    static uint64_t checked_count(double value, uint64_t limit);
    state_vector evaluate_mda(const segment_info& segment, double epoch) const;
    state_vector evaluate_chebyshev(const segment_info& segment, double epoch) const;

public:
    static constexpr size_t DEFAULT_MEMORY_LIMIT = 128ull * 1024 * 1024;
    // Совместимость с именем первого RC.
    static constexpr size_t default_memory_limit = DEFAULT_MEMORY_LIMIT;
    explicit spk_kernel(const std::string& path, size_t memory_limit = DEFAULT_MEMORY_LIMIT);
    const std::vector<segment_info>& segments() const;
    bool buffered() const;
    state_vector evaluate(const segment_info& segment, double epoch) const;
};

class ephemeris {
    std::vector<std::shared_ptr<const spk_kernel>> kernels_;
    state_vector resolve(int target, double epoch, std::vector<int>& chain, bool metadata_only) const;
public:
    void load(const std::string& path, size_t memory_limit = spk_kernel::DEFAULT_MEMORY_LIMIT);
    void require_coverage(int target, double start, double stop) const;
    state_vector state(int target, double epoch) const;
    state_vector relative(int target, int center, double epoch) const;
};

vector3 operator+(vector3 left, vector3 right);
vector3 operator-(vector3 left, vector3 right);
vector3 operator*(vector3 value, double scale);
state_vector operator+(state_vector left, state_vector right);
double dot(vector3 left, vector3 right);
double norm(vector3 value);
vector3 cross(vector3 left, vector3 right);

} // namespace jpl
