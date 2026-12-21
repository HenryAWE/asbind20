#include <asbind20/asbind.hpp>
#include <asbind20/util/compressed_pair.hpp>
#include <asbind_test/framework.hpp>

TEST(CompressedPair, Ordinary)
{
    using asbind20::util::compressed_pair;

    compressed_pair<int, int> p_1{0, 1};
    static_assert(sizeof(p_1) == sizeof(int) * 2);

    EXPECT_EQ(p_1.first(), 0);
    EXPECT_EQ(p_1.second(), 1);

    compressed_pair<int, int> p_2 = p_1;
    EXPECT_EQ(p_2.first(), 0);
    EXPECT_EQ(p_2.second(), 1);

    p_2.first() = 2;
    p_2.second() = 3;
    p_1.swap(p_2);
    EXPECT_EQ(p_1.first(), 2);
    EXPECT_EQ(p_1.second(), 3);
    EXPECT_EQ(p_2.first(), 0);
    EXPECT_EQ(p_2.second(), 1);

    {
        auto& [a, b] = p_1;
        EXPECT_EQ(a, 2);
        EXPECT_EQ(b, 3);
    }
}

namespace test_utility
{
static int counter_1 = 0;

class empty_1
{
public:
    empty_1()
    {
        ++counter_1;
    }
};

class empty_2
{};
} // namespace test_utility

TEST(CompressedPair, Optimized)
{
    using namespace asbind20;
    using util::compressed_pair;
    using util::detail::select_compressed_pair_impl;
    using namespace test_utility;

    EXPECT_EQ(counter_1, 0);

    compressed_pair<std::string, empty_1> p_1;
    static_assert(select_compressed_pair_impl<std::string, empty_1>() == 2);
    static_assert(sizeof(p_1) == sizeof(std::string));
    EXPECT_EQ(counter_1, 1);
    p_1.first() = "hello";
    EXPECT_EQ(std::as_const(p_1).first(), "hello");

    compressed_pair<empty_1, std::string> p_2;
    static_assert(sizeof(p_2) == sizeof(std::string));
    p_2.second() = "hello";
    EXPECT_EQ(std::as_const(p_2).second(), "hello");

    compressed_pair<empty_1, empty_2> p_3;
    static_assert(sizeof(p_3) == 1);
    static_assert(std::is_empty_v<compressed_pair<empty_1, empty_2>>);
    EXPECT_EQ(counter_1, 3);

    compressed_pair<empty_1, empty_1> p_4{};
    static_assert(sizeof(p_4) <= 2);
    static_assert(!std::is_empty_v<compressed_pair<empty_1, empty_1>>);
    EXPECT_EQ(counter_1, 5);
}

namespace test_utility
{
namespace
{
    struct constexpr_empty_1
    {};

    struct constexpr_empty_2
    {};
} // namespace

static constexpr bool constexpr_ordinary()
{
    using asbind20::util::compressed_pair;

    compressed_pair<int, int> p{1, 2};
    compressed_pair<int, int> q{3, 4};
    p.swap(q);
    if(p.first() != 3 || p.second() != 4 || get<0>(q) != 1 || get<1>(q) != 2)
        return false;

    auto& [first, second] = p;
    first = 5;
    second = 6;
    if(p.first() != 5 || p.second() != 6)
        return false;

    compressed_pair<int, int> r(std::move(p));
    return r.first() == 5 && r.second() == 6;
}

static constexpr bool constexpr_empty()
{
    using asbind20::util::compressed_pair;

    compressed_pair<constexpr_empty_1, int> p{constexpr_empty_1{}, 1};
    compressed_pair<int, constexpr_empty_2> q{2, constexpr_empty_2{}};
    compressed_pair<constexpr_empty_1, constexpr_empty_2> r{};
    compressed_pair<constexpr_empty_1, constexpr_empty_1> s{};

    if(p.second() != 1 || q.first() != 2)
        return false;
    if(&get<0>(p) != &p || &get<1>(q) != &q)
        return false;
    static_assert(std::is_empty_v<decltype(r)>);
    static_assert(!std::is_empty_v<decltype(s)>);
    return true;
}

static constexpr bool constexpr_piecewise()
{
    using asbind20::util::compressed_pair;

    compressed_pair<int, int> p(
        std::piecewise_construct, std::forward_as_tuple(7), std::forward_as_tuple(8)
    );
    compressed_pair<constexpr_empty_1, int> q(
        std::piecewise_construct, std::forward_as_tuple(), std::forward_as_tuple(9)
    );
    return p.first() == 7 && p.second() == 8 && q.second() == 9;
}

static_assert(constexpr_ordinary());
static_assert(constexpr_empty());
static_assert(constexpr_piecewise());
} // namespace test_utility
