# HPX Async Demo: Futures and Coroutines

This demonstration shows the benefits of using `hpx::future` and coroutines to enable parallel execution of independent computations. By passing futures through intermediate layers without blocking, we can achieve significant speedup compared to sequential execution.

## Overview

The demo compares two approaches to computing results from three expensive calculations:

1. **Synchronous**: Each calculation blocks until complete before starting the next
2. **Asynchronous**: All calculations launch immediately and run in parallel, with futures passed through intermediate processing layers

## The Calculations

Three CPU-intensive computations are performed:

- **Fibonacci Sum**: 180 million iterations of Fibonacci sequence accumulation (~1000ms)
- **Prime Density**: Trial division primality testing up to 6.2 million (~1000ms)
- **Monte Carlo π**: 50 million random samples for π estimation (~1000ms)

The results are collected into a `Result` struct along with metadata (run_id and timestamp).

## Key Concepts Demonstrated

### 1. Future Pass-Through with Real Work
The `process_with_metadata()` function demonstrates how futures can be forwarded through intermediate layers that do real work with other arguments, without forcing evaluation of the futures:

```cpp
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
```

This demonstrates a practical pattern: processing configuration/metadata while async operations continue in parallel.

### 2. Future Composition
The `combine_results()` function uses `hpx::dataflow()` to combine multiple futures without blocking:

```cpp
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
```

### 3. Coroutine-Based Consumption
The final result is consumed using `co_await` for elegant asynchronous waiting:

```cpp
hpx::future<Result> process_results_coro(hpx::future<Result> result_future) {
  Result result = co_await result_future;
  hpx::cout << "Asynchronous result: fib=" << result.fib 
            << ", prime=" << result.prime 
            << ", pi=" << result.pi << "\n" << std::flush;
  co_return result;
}
```

## Synchronous Execution Flow

```mermaid
sequenceDiagram
    participant Main
    participant Meta as Metadata Processing
    participant Fib as Fibonacci
    participant Prime as Prime Density
    participant MC as Monte Carlo
    
    Main->>Meta: Process metadata
    activate Meta
    Meta->>Meta: Log run_id, timestamp
    Meta-->>Main: done
    deactivate Meta
    
    Main->>Fib: compute_fibonacci_sum(180)
    activate Fib
    Note over Fib: ~1000ms
    Fib-->>Main: result
    deactivate Fib
    
    Main->>Prime: compute_prime_density(6.2M)
    activate Prime
    Note over Prime: ~1000ms
    Prime-->>Main: result
    deactivate Prime
    
    Main->>MC: compute_monte_carlo_pi(50M)
    activate MC
    Note over MC: ~1000ms
    MC-->>Main: result
    deactivate MC
    
    Main->>Main: Create Result struct
    Note over Main: Total: ~3000ms
```

**Total Time**: ~3000ms (sequential execution)

## Asynchronous Execution Flow

```mermaid
sequenceDiagram
    participant Main
    participant Meta as Metadata Processing
    participant Fib as Fibonacci
    participant Prime as Prime Density
    participant MC as Monte Carlo
    participant DF as Dataflow
    
    Main->>Fib: hpx::async(compute_fibonacci_sum)
    Main->>Prime: hpx::async(compute_prime_density)
    Main->>MC: hpx::async(compute_monte_carlo_pi)
    
    activate Fib
    activate Prime
    activate MC
    
    Main->>Meta: process_with_metadata(futures, run_id, timestamp)
    activate Meta
    Note over Meta: Real work: validate run_id,<br/>log timestamp<br/>(futures passed through!)
    Meta-->>Main: FuturesWithMetadata
    deactivate Meta
    
    Main->>DF: combine_results(FuturesWithMetadata)
    activate DF
    
    Note over Fib,MC: All run in parallel<br/>while metadata processed
    
    Fib-->>DF: result (~1000ms)
    deactivate Fib
    Prime-->>DF: result (~1000ms)
    deactivate Prime
    MC-->>DF: result (~1000ms)
    deactivate MC
    
    DF->>DF: Create Result struct
    DF-->>Main: future<Result>
    deactivate DF
    
    Main->>Main: co_await result
    Note over Main: Total: ~1000ms
```

**Total Time**: ~1000ms (parallel execution)

**Key Point**: The metadata processing happens immediately and does real work (validation, logging) while the expensive calculations run in parallel. The futures are passed through `process_with_metadata()` without being touched.

## Performance Results

With balanced workloads (~1000ms each):

- **Synchronous**: ~3000ms total
- **Asynchronous**: ~1000ms total
- **Speedup**: ~3x

The asynchronous version achieves near-linear speedup because all three independent calculations run in parallel on separate cores.

## Building and Running

```bash
cmake --build build
./build/async_demo --hpx:threads=4
```

## Result Structure

The `Result` struct contains both computation results and metadata:

```cpp
struct Result {
  double fib;           // Fibonacci sum result
  double prime;         // Prime density result
  double pi;            // Monte Carlo π estimation
  std::string run_id;   // Run identifier
  long timestamp;       // Timestamp when run started
};
```

This allows verification that each individual calculation produces the same result in both synchronous and asynchronous versions.

## Key Takeaways

1. **Futures enable composition**: Computations can be launched early and their results passed through multiple layers
2. **Pass-through with real work**: Intermediate layers can do real work with some arguments while passing futures through unchanged
3. **No blocking until necessary**: The async pipeline doesn't wait for results until the final `co_await`
4. **Parallelism through independence**: Independent computations automatically run in parallel when launched with `hpx::async()`
5. **Coroutines improve readability**: `co_await` provides sequential-looking code that's actually asynchronous
6. **Practical pattern**: Common in applications where you need to process metadata/configuration while async operations run in parallel
