#include <hpx/hpx_init.hpp>
#include <hpx/execution.hpp>
#include <hpx/algorithm.hpp>
#include <hpx/executors/fork_join_executor.hpp>
#include <hpx/executors/execution_policy_parameters.hpp>
#include <numeric>

#define ANKERL_NANOBENCH_IMPLEMENT
#include <nanobench.h>

#include <vector>

int hpx_main(int argc, char* argv[])
{
    // The size is chosen to fill the M2's shared L2 cache (16 MiB). Using
    // a larger size than this would cause the data to be fetched from main
    // memory. The test would then be limited by the DRAM bandwidth rather
    // than the CPU performance.
    constexpr std::size_t N = 1'000'000;
    std::vector<double> data(N);
    std::iota(data.begin(), data.end(), 1.0);

    std::size_t const num_threads = hpx::get_num_worker_threads();

    ankerl::nanobench::Bench bench;
    bench.title("hpx::reduce benchmarks")
         .unit("reduce")
         .warmup(3)
         .relative(true);

    bench.minEpochIterations(825).run("std::reduce", [&] {
        double result = std::reduce(
            data.begin(), data.end(),
            0.0,
            std::plus<>{});
        ankerl::nanobench::doNotOptimizeAway(result);
    });

    bench.minEpochIterations(825).run("seq", [&] {
        double result = hpx::reduce(
            hpx::execution::seq,
            data.begin(), data.end(),
            0.0,
            std::plus<>{});
        ankerl::nanobench::doNotOptimizeAway(result);
    });

    bench.minEpochIterations(825).run("unseq", [&] {
        double result = hpx::reduce(
            hpx::execution::unseq,
            data.begin(), data.end(),
            0.0,
            std::plus<>{});
        ankerl::nanobench::doNotOptimizeAway(result);
    });

    bench.minEpochIterations(1454).run("par", [&] {
        double result = hpx::reduce(
            hpx::execution::par,
            data.begin(), data.end(),
            0.0,
            std::plus<>{});
        ankerl::nanobench::doNotOptimizeAway(result);
    });

    {
        hpx::execution::experimental::fork_join_executor fj_exec;
        bench.minEpochIterations(14540).run("fork_join dynamic", [&] {
            double result = hpx::reduce(
                hpx::execution::par.on(fj_exec),
                data.begin(), data.end(),
                0.0,
                std::plus<>{});
            ankerl::nanobench::doNotOptimizeAway(result);
        });
    }

    {
        hpx::execution::experimental::fork_join_executor fj_static{
            hpx::threads::thread_priority::bound,
            hpx::threads::thread_stacksize::small_,
            hpx::execution::experimental::fork_join_executor::loop_schedule::static_
        };
        bench.minEpochIterations(14540).run("fork_join static", [&] {
            double result = hpx::reduce(
                hpx::execution::par.on(fj_static),
                data.begin(), data.end(),
                0.0,
                std::plus<>{});
            ankerl::nanobench::doNotOptimizeAway(result);
        });
    }

    {
        hpx::execution::experimental::fork_join_executor fj_low_delay{
            hpx::threads::thread_priority::bound,
            hpx::threads::thread_stacksize::small_,
            hpx::execution::experimental::fork_join_executor::loop_schedule::static_,
            std::chrono::microseconds(50)
        };
        bench.minEpochIterations(14540).run("fork_join low-delay", [&] {
            double result = hpx::reduce(
                hpx::execution::par.on(fj_low_delay),
                data.begin(), data.end(),
                0.0,
                std::plus<>{});
            ankerl::nanobench::doNotOptimizeAway(result);
        });
    }

    {
        hpx::execution::experimental::fork_join_executor fj_high{
            hpx::threads::thread_priority::high,
            hpx::threads::thread_stacksize::small_,
            hpx::execution::experimental::fork_join_executor::loop_schedule::static_,
            std::chrono::microseconds(50)
        };
        bench.minEpochIterations(14540).run("fork_join high-priority", [&] {
            double result = hpx::reduce(
                hpx::execution::par.on(fj_high),
                data.begin(), data.end(),
                0.0,
                std::plus<>{});
            ankerl::nanobench::doNotOptimizeAway(result);
        });
    }

    bench.minEpochIterations(1454).run("par static_chunk", [&] {
        double result = hpx::reduce(
            hpx::execution::par.with(
                hpx::execution::experimental::static_chunk_size(N / num_threads)),
            data.begin(), data.end(),
            0.0,
            std::plus<>{});
        ankerl::nanobench::doNotOptimizeAway(result);
    });

    bench.minEpochIterations(145).run("par_simd", [&] {
        double result = hpx::reduce(
            hpx::execution::par_simd,
            data.begin(), data.end(),
            0.0,
            std::plus<>{});
        ankerl::nanobench::doNotOptimizeAway(result);
    });

    return hpx::finalize();
}

int main(int argc, char* argv[])
{
    return hpx::init(argc, argv);
}
