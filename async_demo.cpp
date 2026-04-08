#include <chrono>
#include <cmath>
#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>
#include <hpx/iostream.hpp>
#include <vector>
#include <string>

using namespace std::chrono;

struct Result {
  double fib;
  double prime;
  double pi;
  std::string run_id;
  long timestamp;
};

// Stage 1: Expensive async computations
hpx::future<double>
compute_fibonacci_sum(int n)
{
  return hpx::async([n]() {
    auto start = steady_clock::now();
    double sum = 0.0;
    double a = 0, b = 1;
    for (int i = 0; i < n * 1000000; ++i) {
      sum += a;
      double next = a + b;
      a = b;
      b = next;
      if (b > 1e100) {
        a = 0;
        b = 1;
      } // Reset to avoid overflow
    }
    auto elapsed =
      duration_cast<milliseconds>(steady_clock::now() - start).count();
    hpx::cout << "[Fibonacci]   Completed in " << elapsed << "ms\n"
              << std::flush;
    return sum;
  });
}

hpx::future<double>
compute_prime_density(int limit)
{
  return hpx::async([limit]() {
    auto start = steady_clock::now();
    int count = 0;
    for (int n = 2; n < limit; ++n) {
      bool is_prime = true;
      for (int i = 2; i * i <= n; ++i) {
        if (n % i == 0) {
          is_prime = false;
          break;
        }
      }
      if (is_prime)
        ++count;
    }
    auto elapsed =
      duration_cast<milliseconds>(steady_clock::now() - start).count();
    hpx::cout << "[Prime]       Completed in " << elapsed << "ms\n"
              << std::flush;
    return static_cast<double>(count) / limit;
  });
}

hpx::future<double>
compute_monte_carlo_pi(int samples)
{
  return hpx::async([samples]() {
    auto start = steady_clock::now();
    int inside = 0;
    unsigned int seed = 12345;
    for (int i = 0; i < samples; ++i) {
      // Use rand_r for thread-safe random generation
      double x = static_cast<double>(rand_r(&seed)) / RAND_MAX;
      double y = static_cast<double>(rand_r(&seed)) / RAND_MAX;
      if (x * x + y * y <= 1.0)
        ++inside;
    }
    auto elapsed =
      duration_cast<milliseconds>(steady_clock::now() - start).count();
    hpx::cout << "[Monte Carlo] Completed in " << elapsed << "ms\n"
              << std::flush;
    return 4.0 * inside / samples;
  });
}

// Stage 2: Metadata processing layer (does real work, passes futures through)
struct FuturesWithMetadata {
  hpx::future<double> fib_future;
  hpx::future<double> prime_future;
  hpx::future<double> pi_future;
  std::string run_id;
  long timestamp;
};

FuturesWithMetadata
process_with_metadata(hpx::future<double> fib_future,
                      hpx::future<double> prime_future,
                      hpx::future<double> pi_future,
                      std::string run_id,
                      long timestamp)
{
  // Do real work with the metadata (not the futures)
  hpx::cout << "[Metadata] Processing run_id: " << run_id 
            << ", timestamp: " << timestamp << "\n" << std::flush;
  
  // Validate run_id (real work)
  if (run_id.empty()) {
    hpx::cout << "[Metadata] Warning: empty run_id\n" << std::flush;
  }
  
  // Log timestamp (real work)
  auto current_time = duration_cast<milliseconds>(
    steady_clock::now().time_since_epoch()).count();
  hpx::cout << "[Metadata] Time since epoch: " << current_time << "ms\n" 
            << std::flush;
  
  // Return futures unchanged - we didn't touch them!
  return FuturesWithMetadata{
    std::move(fib_future),
    std::move(prime_future),
    std::move(pi_future),
    run_id,
    timestamp
  };
}

// Stage 3: Composition layer (combining futures with metadata)
hpx::future<Result>
combine_results(FuturesWithMetadata fwm)
{
  return hpx::dataflow(
    [run_id = std::move(fwm.run_id), timestamp = fwm.timestamp]
    (hpx::future<double> a, hpx::future<double> b, hpx::future<double> c) {
      return Result{a.get(), b.get(), c.get(), run_id, timestamp};
    },
    std::move(fwm.fib_future),
    std::move(fwm.prime_future),
    std::move(fwm.pi_future));
}

// Stage 4: Coroutine-based consumption
hpx::future<Result>
process_results_coro(hpx::future<Result> result_future)
{
  // We use co_await rather than result_future.get() because
  // co_await does not block a thread, it just suspends the coroutine.
  // This is why we have to return a future<Result>.
  Result result = co_await result_future;
  hpx::cout << "Asynchronous result: fib=" << result.fib 
            << ", prime=" << result.prime 
            << ", pi=" << result.pi 
            << " [run_id=" << result.run_id 
            << ", timestamp=" << result.timestamp << "]\n" << std::flush;
  co_return result;
}

// Synchronous version for comparison
Result
synchronous_pipeline(std::string run_id, long timestamp)
{
  hpx::cout << "\n--- Synchronous Version (blocking at each step) ---\n"
            << std::flush;
  
  // Process metadata first
  hpx::cout << "[Metadata] Processing run_id: " << run_id 
            << ", timestamp: " << timestamp << "\n" << std::flush;
  
  auto start = steady_clock::now();

  double fib = compute_fibonacci_sum(180).get();       // Block
  double prime = compute_prime_density(6200000).get(); // Block
  double pi = compute_monte_carlo_pi(50000000).get();  // Block

  auto elapsed =
    duration_cast<milliseconds>(steady_clock::now() - start).count();
  return Result{fib, prime, pi, run_id, timestamp};
}

// Asynchronous version
hpx::future<Result>
asynchronous_pipeline(std::string run_id, long timestamp)
{
  hpx::cout << "\n--- Asynchronous Version (futures passed through) ---\n"
            << std::flush;

  // Stage 1: Launch all computations immediately (non-blocking)
  auto fib_future = compute_fibonacci_sum(180);
  auto prime_future = compute_prime_density(6200000);
  auto pi_future = compute_monte_carlo_pi(50000000);

  // Stage 2: Process metadata without blocking on futures
  // This demonstrates passing futures through a function that does real work
  // with other arguments but doesn't touch the futures
  auto fwm = process_with_metadata(
    std::move(fib_future),
    std::move(prime_future),
    std::move(pi_future),
    run_id,
    timestamp);

  // Stage 3: Compose without blocking
  return combine_results(std::move(fwm));
}

int
main()
{
  hpx::cout << "=== HPX Future and Coroutine Demonstration ===\n" << std::flush;

  // Generate metadata for this run
  std::string run_id = "demo-run-001";
  long timestamp = duration_cast<milliseconds>(
    steady_clock::now().time_since_epoch()).count();

  // Run synchronous version
  auto sync_start = steady_clock::now();
  Result sync_result = synchronous_pipeline(run_id, timestamp);
  auto sync_elapsed =
    duration_cast<milliseconds>(steady_clock::now() - sync_start).count();
  hpx::cout << "Synchronous result: fib=" << sync_result.fib 
            << ", prime=" << sync_result.prime 
            << ", pi=" << sync_result.pi 
            << " [run_id=" << sync_result.run_id << "]\n" << std::flush;
  hpx::cout << "Synchronous total time: " << sync_elapsed << "ms\n"
            << std::flush;

  // Run asynchronous version
  auto async_start = steady_clock::now();
  auto result_future = asynchronous_pipeline(run_id, timestamp);

  // Use coroutine to await final result.
  // The call to get() here will block the main thread until the result is
  // ready, but the computations will have been running concurrently.
  Result async_result = process_results_coro(std::move(result_future)).get();

  auto async_elapsed =
    duration_cast<milliseconds>(steady_clock::now() - async_start).count();
  hpx::cout << "Asynchronous total time: " << async_elapsed << "ms\n"
            << std::flush;

  // Verify results match
  double fib_diff = std::abs(sync_result.fib - async_result.fib);
  double prime_diff = std::abs(sync_result.prime - async_result.prime);
  double pi_diff = std::abs(sync_result.pi - async_result.pi);
  
  hpx::cout << "\n=== Verification ==="
            << "\nFibonacci:   sync=" << sync_result.fib << ", async=" << async_result.fib 
            << ", diff=" << fib_diff << (fib_diff < 1e-6 ? " (PASS)" : " (FAIL)")
            << "\nPrime:       sync=" << sync_result.prime << ", async=" << async_result.prime 
            << ", diff=" << prime_diff << (prime_diff < 1e-6 ? " (PASS)" : " (FAIL)")
            << "\nMonte Carlo: sync=" << sync_result.pi << ", async=" << async_result.pi 
            << ", diff=" << pi_diff << (pi_diff < 1e-6 ? " (PASS)" : " (FAIL)")
            << "\n"
            << std::flush;

  double speedup = static_cast<double>(sync_elapsed) / async_elapsed;
  hpx::cout << "\nSpeedup: " << speedup << "x\n" << std::flush;

  return 0;
}
