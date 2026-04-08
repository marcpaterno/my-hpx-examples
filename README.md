# HPX Examples

A collection of examples demonstrating HPX (High Performance ParalleX) features and patterns.

## Examples

### Async Demo
Demonstrates futures, coroutines, and the pattern of passing futures through intermediate layers while doing real work with other arguments. Shows ~3x speedup from parallel execution.

See [async_demo.md](async_demo.md) for details.

```bash
./build/async_demo --hpx:threads=4
```

### Vectorization Demo
Benchmarks various HPX execution policies and executor strategies for `hpx::reduce`, comparing sequential, SIMD, and parallel approaches.

See [VECTORIZATION_DEMO.md](VECTORIZATION_DEMO.md) for details.

```bash
./build/vectorization_demo --hpx:threads=8
```

## Building HPX (prerequisite)

### Prerequisites

- C++23-capable compiler (GCC 11+, Clang 14+, or MSVC 2022+)
- CMake 3.22+
- Ninja (recommended) or Make
- MPI implementation (OpenMPI, MPICH, or Intel MPI)
- jemalloc (optional but recommended)

### Basic Build Instructions

1. **Clone HPX:**
   ```bash
   git clone https://github.com/STEllAR-GROUP/hpx.git <HPX_SOURCE_DIR>
   cd <HPX_SOURCE_DIR>
   git checkout v1.10.0  # or desired version
   ```

2. **Configure and build:**
   ```bash
   cmake -B build -G Ninja \
     -DCMAKE_INSTALL_PREFIX=<HPX_INSTALL_PREFIX> \
     -DCMAKE_BUILD_TYPE=Release \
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
     -DHPX_WITH_FETCH_ASIO=ON
   
   cmake --build build
   cmake --install build
   ```

   Replace `<HPX_SOURCE_DIR>` and `<HPX_INSTALL_PREFIX>` with your desired paths.

### Platform-Specific Notes

#### macOS (Apple Silicon/Intel with Homebrew)

Install dependencies:
```bash
brew install cmake ninja llvm open-mpi jemalloc
```

Optional: Use Homebrew LLVM for better C++23 support:
```bash
cmake -B build -G Ninja \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ \
  -DMPI_CXX_COMPILER=/opt/homebrew/bin/mpicxx \
  -DCMAKE_INSTALL_PREFIX=<HPX_INSTALL_PREFIX> \
  -DCMAKE_BUILD_TYPE=Release \
  [... other HPX options from above ...]
```

#### Linux (Using Conda - Recommended)

System compilers on many Linux distributions are too old for C++23. Using conda provides a modern toolchain:

1. **Install Miniforge/Miniconda** (if not already installed):
   ```bash
   # Download and install Miniforge
   wget https://github.com/conda-forge/miniforge/releases/latest/download/Miniforge3-Linux-x86_64.sh
   bash Miniforge3-Linux-x86_64.sh
   ```

2. **Create and activate environment:**
   ```bash
   conda create -n hpx-dev
   conda activate hpx-dev
   ```

3. **Install dependencies:**
   ```bash
   conda install -c conda-forge cmake ninja compilers mpich-mpicxx boost
   ```

   **Note:** We omit `jemalloc` from the conda environment because it can cause allocator conflicts with system libraries, leading to segmentation faults.

4. **Configure HPX:**
   ```bash
   cmake -B build -G Ninja \
     -DCMAKE_CXX_COMPILER=mpicxx \
     -DCMAKE_INSTALL_PREFIX=<HPX_INSTALL_PREFIX> \
     -DCMAKE_BUILD_TYPE=Release \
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
     -DHPX_WITH_FETCH_ASIO=ON \
     -DHPX_WITH_FETCH_HWLOC=ON \
     -DHPX_WITH_MALLOC=system
   
   cmake --build build
   cmake --install build
   ```

   **Important notes:**
   - Using `mpicxx` as the compiler ensures MPI is properly configured. The `mpicxx` wrapper uses the conda C++ compiler internally.
   - **`-DHPX_WITH_MALLOC=system` is required** to avoid crashes with conda's jemalloc. Even without specifying jemalloc, CMake may auto-detect and enable it, causing segmentation faults during shutdown due to allocator conflicts between system glibc and conda's jemalloc.
   - `-DHPX_WITH_FETCH_HWLOC=ON` is needed on Linux to let HPX fetch its own hwloc library.

#### Linux (System Packages - Advanced)

If you have a recent distribution with GCC 11+ or Clang 14+:

**Ubuntu/Debian:**
```bash
sudo apt-get install cmake ninja-build g++-11 libopenmpi-dev libjemalloc-dev libhwloc-dev
```

**RHEL/CentOS/Fedora:**
```bash
sudo dnf install cmake ninja-build gcc-c++ openmpi-devel jemalloc-devel hwloc-devel
```

Then configure with `-DHPX_WITH_FETCH_HWLOC=ON` if hwloc is not found automatically.

### Performance Optimization (Optional)

For maximum performance, add architecture-specific flags:

```bash
-DCMAKE_CXX_FLAGS="-march=native -ffast-math -fno-strict-aliasing"
```

**Note:** `-march=native` optimizes for your CPU but makes binaries non-portable.

## Building This Project

### Prerequisites

- HPX installed (see above)
- CMake 3.22+
- Ninja (recommended)

### Build Instructions

```bash
cmake -B build -G Ninja \
  -DCMAKE_PREFIX_PATH=<HPX_INSTALL_PREFIX>

cmake --build build
```

If HPX is not in a standard location, use `CMAKE_PREFIX_PATH` to help CMake find it.

### Platform-Specific Notes

#### macOS with Homebrew LLVM

If you built HPX with Homebrew LLVM, use the same compiler for this project:

```bash
cmake -B build -G Ninja \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ \
  -DCMAKE_PREFIX_PATH=<HPX_INSTALL_PREFIX>

cmake --build build
```

## Dependencies

- **HPX** with `DATAPAR` enabled (EVE backend), MPI parcelport, and C++23
- **nanobench** v4.3.11 (fetched automatically via `FetchContent`)
