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

## Dependencies

- **HPX** with `DATAPAR` enabled (EVE backend), MPI parcelport, and C++23 — installed to `$HOME/MyProjects/hpx-install`
- **nanobench** v4.3.11 (fetched automatically via `FetchContent`)
- **LLVM/Clang** (Homebrew) as the C++ compiler

## Building this project

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++
cmake --build build
```

The build system locates HPX via `$HOME/MyProjects/hpx-install`. Compiler flags `-O3 -march=native -ffast-math` are applied automatically.

## Building HPX (prerequisite)

```bash
cmake -G Ninja $HOME/repos/hpx \
  -DCMAKE_INSTALL_PREFIX=$HOME/MyProjects/hpx-install \
  -DHPX_WITH_CXX_STANDARD=23 \
  -DHPX_WITH_DATAPAR=ON \
  -DHPX_WITH_DATAPAR_BACKEND=EVE \
  -DHPX_WITH_DATAPAR_EVE=ON \
  -DHPX_WITH_EXAMPLES=OFF \
  -DHPX_WITH_TESTS=OFF \
  -DHPX_WITH_FETCH_EVE=ON \
  -DHPX_WITH_MPI=ON \
  -DHPX_WITH_PARCELPORT_MPI=ON \
  -DHPX_WITH_COROUTINES=ON \
  -DHPX_WITH_MALLOC=jemalloc \
  -DHPX_WITH_FETCH_ASIO=ON \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ \
  -DMPI_CXX_COMPILER=/opt/homebrew/bin/mpicxx \
  -DCMAKE_CXX_FLAGS="-O3 -march=native -ffast-math -fno-strict-aliasing"
```

## Running

```bash
./build/vectorization_demo --hpx:threads=8
```

nanobench prints a relative-performance table with each variant's speed compared to `std::reduce`.
