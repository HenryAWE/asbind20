// Benchmark the inline (SSO) capacity of asbind20::container::small_vector.
//
// The container is type-erased, so only StaticCapacityBytes changes the layout;
// the element type is selected at runtime through the AngelScript type id.
//
// Workloads:
//   push_single : construct -> push N elements -> destroy (one array at a time)
//   push_pool   : 8192 live arrays, each constructed -> filled -> destroyed
//   copy_single : copy a pre-built N-element array
//   push_move   : construct -> push N -> move-construct (the usual "return by value")
//
// Results are emitted as Google Benchmark JSON and post-processed by
// analyze_small_vector.py.

#include "shared_bench_lib.hpp"
#include <asbind20/container/small_vector.hpp>

#include <cstdint>
#include <new>

#if defined(__GNUC__) || defined(__clang__)
#    define ASBIND_BENCH_NOINLINE __attribute__((noinline, aligned(64)))
#else
#    define ASBIND_BENCH_NOINLINE
#endif

namespace
{
using asbind20::container::small_vector;
using asbind20::container::typeinfo_identity;

template <typename T>
inline constexpr int as_type_id_v = 0;

template <>
inline constexpr int as_type_id_v<std::int8_t> = AS_NAMESPACE_QUALIFIER asTYPEID_INT8;
template <>
inline constexpr int as_type_id_v<std::int32_t> = AS_NAMESPACE_QUALIFIER asTYPEID_INT32;
template <>
inline constexpr int as_type_id_v<double> = AS_NAMESPACE_QUALIFIER asTYPEID_DOUBLE;

template <std::size_t StaticCapacityBytes>
using sv_type = small_vector<
    typeinfo_identity,
    StaticCapacityBytes,
    std::allocator<void>>;

constexpr std::size_t pool_size = 8192;
constexpr std::size_t max_pool_object_size = 256;

// Use one process-wide, maximally aligned pool for all capacities.  A fresh
// allocation per benchmark made the result depend on the address returned by
// the allocator (cache-set aliasing), which is not what this benchmark is
// meant to measure.  Keeping this outside the benchmark template also avoids
// allocating one pool per <capacity, element-type> instantiation.
std::byte* get_pool_storage()
{
    static std::byte* const pool_storage = []() -> std::byte*
    {
        return static_cast<std::byte*>(
            ::operator new(
                pool_size * max_pool_object_size,
                std::align_val_t{64}
            )
        );
    }();
    return pool_storage;
}

// Avoid pulling in every capacity for every benchmark body: T only affects
// the loop, not the container instantiation.
template <std::size_t C, typename T>
sv_type<C> make_vector()
{
    return sv_type<C>(nullptr, as_type_id_v<T>);
}

template <std::size_t C, typename T>
void fill(sv_type<C>& v, int n)
{
    T value{};
    for(int i = 0; i < n; ++i)
    {
        value = static_cast<T>(i + 1);
        v.push_back(&value);
    }
}

template <std::size_t C, typename T>
ASBIND_BENCH_NOINLINE
void BM_push_single(benchmark::State& state)
{
    const int n = static_cast<int>(state.range(0));
    for(auto _ : state)
    {
        auto v = make_vector<C, T>();
        fill<C, T>(v, n);
        benchmark::DoNotOptimize(v.data());
        benchmark::DoNotOptimize(v.size());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(n ? n : 1));
}

template <std::size_t C, typename T>
ASBIND_BENCH_NOINLINE
void BM_push_pool(benchmark::State& state)
{
    const int n = static_cast<int>(state.range(0));
    using vec = sv_type<C>;
    static_assert(sizeof(vec) <= max_pool_object_size);

    auto* arrays = reinterpret_cast<vec*>(get_pool_storage());

    for(auto _ : state)
    {
        for(std::size_t i = 0; i < pool_size; ++i)
        {
            new(&arrays[i]) vec(nullptr, as_type_id_v<T>);
            fill<C, T>(arrays[i], n);
            benchmark::DoNotOptimize(arrays[i].data());
        }
        for(std::size_t i = 0; i < pool_size; ++i)
            arrays[i].~vec();
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(
        state.iterations() * static_cast<std::int64_t>(pool_size) *
        static_cast<std::int64_t>(n ? n : 1)
    );
}

template <std::size_t C, typename T>
ASBIND_BENCH_NOINLINE
void BM_copy_single(benchmark::State& state)
{
    const int n = static_cast<int>(state.range(0));
    auto src = make_vector<C, T>();
    fill<C, T>(src, n);

    for(auto _ : state)
    {
        sv_type<C> dst(src);
        benchmark::DoNotOptimize(dst.data());
        benchmark::DoNotOptimize(dst.size());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(n ? n : 1));
}

template <std::size_t C, typename T>
ASBIND_BENCH_NOINLINE
void BM_push_move(benchmark::State& state)
{
    const int n = static_cast<int>(state.range(0));
    for(auto _ : state)
    {
        auto src = make_vector<C, T>();
        fill<C, T>(src, n);
        sv_type<C> dst(std::move(src));
        benchmark::DoNotOptimize(dst.data());
        benchmark::DoNotOptimize(dst.size());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(n ? n : 1));
}

void common_args(benchmark::internal::Benchmark* b)
{
    for(int n : {0, 1, 2, 4, 6, 8, 12, 16})
        b->Arg(n);
    b->ArgName("n")
        ->Unit(benchmark::kMicrosecond)
        ->MinTime(0.15)
        ->Repetitions(3);
}

#define REGISTER_WORKLOADS(C, T, TAG)                                      \
    BENCHMARK_TEMPLATE(BM_push_single, C, T)                               \
        ->Name("push_single/" TAG "/C" #C)                                 \
        ->Apply(common_args);                                              \
    BENCHMARK_TEMPLATE(BM_push_pool, C, T)                                 \
        ->Name("push_pool/" TAG "/C" #C)                                   \
        ->Apply(common_args);                                              \
    BENCHMARK_TEMPLATE(BM_copy_single, C, T)                               \
        ->Name("copy_single/" TAG "/C" #C)                                 \
        ->Apply(common_args);                                              \
    BENCHMARK_TEMPLATE(BM_push_move, C, T)                                 \
        ->Name("push_move/" TAG "/C" #C)                                   \
        ->Apply(common_args)

#define REGISTER_CAPACITIES(T, TAG) \
    REGISTER_WORKLOADS(8, T, TAG); \
    REGISTER_WORKLOADS(16, T, TAG); \
    REGISTER_WORKLOADS(24, T, TAG); \
    REGISTER_WORKLOADS(32, T, TAG); \
    REGISTER_WORKLOADS(40, T, TAG); \
    REGISTER_WORKLOADS(48, T, TAG); \
    REGISTER_WORKLOADS(56, T, TAG); \
    REGISTER_WORKLOADS(64, T, TAG); \
    REGISTER_WORKLOADS(72, T, TAG); \
    REGISTER_WORKLOADS(88, T, TAG); \
    REGISTER_WORKLOADS(104, T, TAG); \
    REGISTER_WORKLOADS(120, T, TAG); \
    REGISTER_WORKLOADS(136, T, TAG)

REGISTER_CAPACITIES(std::int8_t, "i8");
REGISTER_CAPACITIES(std::int32_t, "i32");
REGISTER_CAPACITIES(double, "f64");

#undef REGISTER_CAPACITIES
#undef REGISTER_WORKLOADS
#undef ASBIND_BENCH_NOINLINE
} // namespace

BENCHMARK_MAIN();
