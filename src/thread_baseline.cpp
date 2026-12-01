#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

namespace {
struct Result {
  std::size_t completed = 0;
  std::uint64_t checksum = 0;
  std::exception_ptr error;
};

std::size_t parse_count(std::string_view text) {
  std::size_t value = 0;
  const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
  if (ec != std::errc{} || end != text.data() + text.size()) {
    throw std::invalid_argument("expected a non-negative integer");
  }
  return value;
}

int run(std::size_t workers, std::size_t total) {
  if (workers == 0) {
    throw std::invalid_argument("worker count must be positive");
  }
  const auto q = total / workers;
  const auto r = total % workers;
  std::vector<Result> results(workers);
  {
    std::vector<std::jthread> threads;
    threads.reserve(workers);
    for (std::size_t i = 0; i < workers; ++i) {
      const auto begin = i * q + std::min(i, r);
      const auto end = begin + q + (i < r ? 1 : 0);
      threads.emplace_back([&, i, begin, end] {
        Result local;
        try {
          for (auto index = begin; index < end; ++index) {
            local.checksum += static_cast<std::uint64_t>(index) ^ std::uint64_t{0x9e3779b9};
            ++local.completed;
          }
        } catch (...) {
          local.error = std::current_exception();
        }
        results[i] = local;
      });
    }
  } // All jthreads join before the main thread reads results.

  std::size_t completed = 0;
  std::uint64_t checksum = 0;
  bool failed = false;
  for (std::size_t i = 0; i < workers; ++i) {
    const auto& result = results[i];
    completed += result.completed;
    checksum += result.checksum;
    if (result.error) {
      failed = true;
      try {
        std::rethrow_exception(result.error);
      } catch (const std::exception& e) {
        std::cerr << "worker " << i << ": " << e.what() << '\n';
      } catch (...) {
        std::cerr << "worker " << i << ": unknown exception\n";
      }
    }
    if (result.completed != q + (i < r ? 1 : 0)) {
      failed = true;
    }
  }
  std::cout << "workers=" << workers << " total=" << total << " completed=" << completed
            << " checksum=" << checksum << '\n';
  return !failed && completed == total ? 0 : 1;
}
} // namespace

int main(int argc, char** argv) {
  try {
    if (argc != 3) {
      throw std::invalid_argument("usage: runtime <workers> <total>");
    }
    return run(parse_count(argv[1]), parse_count(argv[2]));
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  } catch (...) {
    std::cerr << "unknown exception\n";
    return 1;
  }
}
