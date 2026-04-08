# HPX Vectorization Demo

A benchmark comparing execution policies and executor strategies for `hpx::reduce` on a 1,000,000-element `double` array. The dataset is sized to fit within an Apple M2's shared L2 cache (16 MiB), isolating CPU throughput from DRAM bandwidth.

## What it benchmarks

Each variant reduces the same array using `std::plus<>` and is measured with [nanobench](https://github.com/martinus/nanobench):

| Variant | Description |
|---|---|
| `std::reduce` | Baseline: standard library sequential reduce |
| `seq` | `hpx::execution::seq` — HPX sequential policy |
| `unseq` | `hpx::execution::unseq` — SIMD vectorization, single-threaded |
| `par` | `hpx::execution::par` — HPX thread pool, dynamic scheduling |
| `fork_join dynamic` | `fork_join_executor` with dynamic loop schedule |
| `fork_join static` | `fork_join_executor` with static loop schedule, bound priority |
| `fork_join low-delay` | Static fork-join with 50 µs spin-wait threshold |
| `fork_join high-priority` | Static fork-join with high thread priority and 50 µs spin-wait |
| `par static_chunk` | `par` with `static_chunk_size` set to `N / num_threads` |
| `par_simd` | `hpx::execution::par_simd` — parallel + SIMD (EVE backend) |

## Running

```bash
./build/vectorization_demo --hpx:threads=8
```

nanobench prints a relative-performance table with each variant's speed compared to `std::reduce`.
