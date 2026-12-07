#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <list>
#include <memory>
#include <new>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

class Arena {
public:
    explicit Arena(std::size_t bytes)
        : storage_(bytes ? std::make_unique<std::byte[]>(bytes) : nullptr),
          capacity_(bytes) {}

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;
    Arena(Arena&&) noexcept = default;
    Arena& operator=(Arena&&) noexcept = default;

    void* allocate(std::size_t bytes, std::size_t alignment) {
        const std::uintptr_t base =
            reinterpret_cast<std::uintptr_t>(storage_.get());
        const std::uintptr_t current = base + offset_;
        const std::uintptr_t aligned =
            (current + alignment - 1) & ~(static_cast<std::uintptr_t>(alignment) - 1);
        const std::size_t padding = static_cast<std::size_t>(aligned - current);

        if (offset_ + padding > capacity_ ||
            bytes > capacity_ - offset_ - padding) {
            throw std::bad_alloc();
        }

        offset_ += padding + bytes;
        return reinterpret_cast<void*>(aligned);
    }

    void reset() noexcept { offset_ = 0; }

private:
    std::unique_ptr<std::byte[]> storage_;
    std::size_t capacity_{};
    std::size_t offset_{};
};

class ArenaList {
    struct Node {
        int value;
        Node* next;
    };

public:
    explicit ArenaList(std::size_t count)
        : arena_(count * (sizeof(Node) + alignof(Node))) {}

    void push_back(int value) {
        void* memory = arena_.allocate(sizeof(Node), alignof(Node));
        Node* node = new (memory) Node{value, nullptr};

        if (tail_) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
    }

    std::uint64_t checksum() const noexcept {
        std::uint64_t sum = 0;
        for (Node* node = head_; node; node = node->next) {
            sum += static_cast<std::uint64_t>(node->value);
        }
        return sum;
    }

    std::size_t size() const noexcept { return size_; }

private:
    Arena arena_;
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

using Clock = std::chrono::steady_clock;

template <typename Fn>
double time_ms(Fn&& fn) {
    const auto start = Clock::now();
    fn();
    const auto stop = Clock::now();
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const std::size_t middle = values.size() / 2;
    if (values.size() % 2 == 0) {
        return (values[middle - 1] + values[middle]) / 2.0;
    }
    return values[middle];
}

template <typename BuildFn, typename SumFn>
void run_case(const std::string& name, std::size_t n, int repetitions,
              BuildFn build, SumFn sum) {
    std::vector<double> insert_times;
    std::vector<double> iteration_times;
    std::uint64_t expected_checksum = 0;

    for (int rep = 0; rep < repetitions; ++rep) {
        auto container = build(n, insert_times);
        const std::uint64_t checksum = sum(container);

        if (rep == 0) {
            expected_checksum = checksum;
        } else if (checksum != expected_checksum) {
            throw std::runtime_error("Checksum mismatch in " + name);
        }

        // Warm-up traversal, followed by a timed traversal.
        volatile std::uint64_t warmup = sum(container);
        (void)warmup;

        const double traversal_ms = time_ms([&] {
            volatile std::uint64_t result = sum(container);
            (void)result;
        });
        iteration_times.push_back(traversal_ms);
    }

    std::cout << name << ','
              << n << ','
              << median(insert_times) << ','
              << median(iteration_times) << ','
              << expected_checksum << '\n';
}

int main(int argc, char** argv) {
    std::size_t n = 1'000'000;
    int repetitions = 5;

    try {
        if (argc > 1) n = static_cast<std::size_t>(std::stoull(argv[1]));
        if (argc > 2) repetitions = std::stoi(argv[2]);
        if (n == 0 || repetitions < 1) {
            throw std::invalid_argument("N and repetitions must be positive");
        }
    } catch (const std::exception& e) {
        std::cerr << "Usage: " << argv[0] << " [element_count] [repetitions]\n"
                  << "Error: " << e.what() << '\n';
        return 1;
    }

    std::cout << "container,elements,insert_median_ms,iterate_median_ms,checksum\n";

    run_case(
        "vector", n, repetitions,
        [](std::size_t count, std::vector<double>& times) {
            std::vector<int> values;
            const double elapsed = time_ms([&] {
                for (std::size_t i = 0; i < count; ++i)
                    values.push_back(static_cast<int>(i % 1000));
            });
            times.push_back(elapsed);
            return values;
        },
        [](const std::vector<int>& values) {
            return std::accumulate(values.begin(), values.end(), std::uint64_t{0});
        });

    run_case(
        "list", n, repetitions,
        [](std::size_t count, std::vector<double>& times) {
            std::list<int> values;
            const double elapsed = time_ms([&] {
                for (std::size_t i = 0; i < count; ++i)
                    values.push_back(static_cast<int>(i % 1000));
            });
            times.push_back(elapsed);
            return values;
        },
        [](const std::list<int>& values) {
            std::uint64_t sum = 0;
            for (int value : values) sum += static_cast<std::uint64_t>(value);
            return sum;
        });

    run_case(
        "arena_list", n, repetitions,
        [](std::size_t count, std::vector<double>& times) {
            ArenaList values(count);
            const double elapsed = time_ms([&] {
                for (std::size_t i = 0; i < count; ++i)
                    values.push_back(static_cast<int>(i % 1000));
            });
            times.push_back(elapsed);
            return values;
        },
        [](const ArenaList& values) { return values.checksum(); });

    return 0;
}
