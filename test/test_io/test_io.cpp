#include <gtest/gtest.h>
#include <asbind20/asbind.hpp>
#include <asbind_test/framework.hpp>
#include <asbind20/io/stream.hpp>
#include <asbind20/io/script_enum_io.hpp>
#include <sstream>

TEST(TestIO, EnumMap)
{
    using namespace asbind20;
    auto engine = make_script_engine();

    auto* m = create_module(engine, "test");
    ASSERT_THAT(m, ::testing::NotNull());
    m->AddScriptSection("test", "enum E {a=0,b=0,c=1}; E val = E(-1);");
    ASSERT_GE(m->Build(), 0);
    auto* ti = m->GetTypeInfoByName("E");
    ASSERT_THAT(ti, ::testing::NotNull());

    {
        io::enum_names_map empty_map(nullptr);
        EXPECT_EQ(empty_map.size(), 0);
        EXPECT_EQ(empty_map.unique_key_count(), 0);
        EXPECT_THAT(empty_map, ::testing::IsEmpty());
        EXPECT_FALSE(empty_map);
    }

    io::enum_names_map em(*ti);
    EXPECT_EQ(em.size(), 3);
    EXPECT_EQ(em.unique_key_count(), 2);
    EXPECT_EQ(em.count(-1), 0);
    EXPECT_EQ(em.count(0), 2);
    EXPECT_EQ(em.count(1), 1);
    EXPECT_THAT(em, ::testing::Not(::testing::IsEmpty()));
    EXPECT_TRUE(em);

    using ::testing::_;
    using ::testing::Pair;
    EXPECT_THAT(em, ::testing::Contains(Pair(_, "a")));
    EXPECT_THAT(em, ::testing::Contains(Pair(_, "b")));
    EXPECT_THAT(em, ::testing::Contains(Pair(_, "c")));

    EXPECT_FALSE(em.contains(-1));
    EXPECT_TRUE(em.contains(0));
    EXPECT_TRUE(em.contains(1));
    EXPECT_FALSE(em.is_ambiguous(-1));
    EXPECT_TRUE(em.is_ambiguous(0));
    EXPECT_FALSE(em.is_ambiguous(1));

    EXPECT_EQ(em.description(-1), "E(-1)");
    EXPECT_EQ(em.description(0), "a");
    EXPECT_EQ(em.description(1), "c");

    auto out_it_helper = [&em](compat::script_enum_value_type key)
    {
        std::vector<char> buf;
        buf.resize(64);
        auto it = em.copy_description_to(buf.begin(), key);

        return std::string(buf.begin(), it);
    };

    EXPECT_EQ(out_it_helper(-1), "E(-1)");
    EXPECT_EQ(out_it_helper(0), "a");
    EXPECT_EQ(out_it_helper(1), "c");
}

TEST(TestIO, IOStreamWrapper)
{
    std::stringstream ss;

    {
        auto engine = asbind20::make_script_engine();
        asbind_test::setup_message_callback(engine);

        auto* m = asbind20::create_module(engine, "test");
        m->AddScriptSection("test.as", "int getval() { return 1013; }");
        ASSERT_GE(m->Build(), 0);

        ASSERT_GE(asbind20::save_byte_code(ss, m, false), 0);
    }

    {
        auto engine = asbind20::make_script_engine();
        asbind_test::setup_message_callback(engine);

        auto* m = asbind20::create_module(engine, "test");
        {
            auto [r, debug_info_stripped] = asbind20::load_byte_code(ss, m);
            ASSERT_GE(r, 0);
            EXPECT_FALSE(debug_info_stripped);
        }

        auto* getval = m->GetFunctionByDecl("int getval()");
        ASSERT_THAT(getval, ::testing::NotNull());

        asbind20::request_context ctx(engine);
        auto result = asbind20::script_invoke<int>(ctx, getval);
        ASBIND_TEST_ASSERT_INVOKE_RESULT(result);
        EXPECT_EQ(result.value(), 1013);
    }
}

TEST(TestIO, MemoryWrapper)
{
    std::vector<std::byte> buf;

    {
        auto engine = asbind20::make_script_engine();
        asbind_test::setup_message_callback(engine);

        auto* m = asbind20::create_module(engine, "test");
        m->AddScriptSection("test.as", "int f(int add) { return 1000 + add; }");
        ASSERT_GE(m->Build(), 0);

        ASSERT_GE(
            asbind20::save_byte_code(std::back_inserter(buf), m, true), 0
        );
    }

    {
        auto engine = asbind20::make_script_engine();
        asbind_test::setup_message_callback(engine);

        auto* m = asbind20::create_module(engine, "test");
        {
            auto result = asbind20::load_byte_code(buf, m);
            auto [r, debug_info_stripped] = result;
            ASSERT_GE(r, 0);
            EXPECT_TRUE(result);
            EXPECT_TRUE(debug_info_stripped);
        }

        auto* getval = m->GetFunctionByDecl("int f(int)");
        ASSERT_THAT(getval, ::testing::NotNull());

        asbind20::request_context ctx(engine);
        auto result = asbind20::script_invoke<int>(ctx, getval, 13);
        ASBIND_TEST_ASSERT_INVOKE_RESULT(result);
        EXPECT_EQ(result.value(), 1013);
    }
}
