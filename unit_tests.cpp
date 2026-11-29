#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN

#include "lib/doctest.h"
#include "strong.h"

namespace example_skills_1 {
    struct skill_a;
    struct skill_b;
    struct skill_c;
    struct skill_d;

    struct skill_a {
        using family = ops::access;
        using needs = skills<skill_b, skill_c>;

        template <typename S>
        struct mixin {};
    };

    struct skill_b {
        using family = ops::addition;

        template <typename S>
        struct mixin {};
    };

    struct skill_c {
        using family = ops::equality;
        using needs = skill_d;

        template <typename S>
        struct mixin {};
    };

    struct skill_d {
        using family = ops::hashing;

        template <typename T>
        static constexpr bool accepts = true;

        template <typename S>
        struct mixin {};
    };
} // namespace example_skills_1

namespace example_skills_2 {
    struct odd_check;
    struct even_check;

    struct odd_check {
        using needs = even_check;

        template <typename S>
        struct mixin {
            constexpr bool is_odd(int n) {
                if (n == 0) {
                    return false;
                }

                S& self = static_cast<S&>(*this);
                return self.is_even(n - 1);
            }
        };
    };

    struct even_check {
        using needs = odd_check;

        template <typename S>
        struct mixin {
            constexpr bool is_even(int n) {
                if (n == 0) {
                    return true;
                }

                S& self = static_cast<S&>(*this);
                return self.is_odd(n - 1);
            }
        };
    };
} // namespace example_skills_2

namespace example_classes {
    class example_class {
    public:
        int test;
    };

    class example_abstract_class {
    public:
        virtual ~example_abstract_class() {}
        virtual void test() = 0;
    };
} // namespace example_classes

TEST_CASE("strong_details") {
    SUBCASE("strong_value") {
        using namespace example_classes;

        static_assert(strong_details::strong_value<int>);
        static_assert(strong_details::strong_value<float>);
        static_assert(strong_details::strong_value<std::string>);
        static_assert(strong_details::strong_value<example_class>);

        // const not allowed
        static_assert(!strong_details::strong_value<const int>);
        static_assert(!strong_details::strong_value<const std::string>);
        static_assert(!strong_details::strong_value<volatile float>);

        // volatile not allowed
        static_assert(!strong_details::strong_value<float[]>);

        // abstract classes not allowed
        static_assert(std::is_abstract_v<example_abstract_class>);
        static_assert(!strong_details::strong_value<example_abstract_class>);

        // C arrays not allowed
        static_assert(!strong_details::strong_value<void(int)>);

        // functions not allowed
        static_assert(!strong_details::strong_value<char*(float, float)>);
    }

    SUBCASE("has_family_defined") {
        static_assert(strong_details::has_family_defined<addable>);
        static_assert(!strong_details::has_family_defined<divisible_by<double, double>>);
    }

    SUBCASE("has_accepts_defined") {
        using namespace example_skills_1;

        struct int_wrapper {
            int value;
        };

        // Some skills with accepts defined...
        static_assert(strong_details::has_accepts_defined<skill_d, int>);
        static_assert(strong_details::has_accepts_defined<addable, int_wrapper>);

        // ...and some skills w/o accepts defined
        static_assert(!strong_details::has_accepts_defined<skill_a, int>);
        static_assert(!strong_details::has_accepts_defined<equality, double>);
        static_assert(!strong_details::has_accepts_defined<printable<"m">, int_wrapper>);
    }

    SUBCASE("contains_family") {
        static_assert(strong_details::contains_family<ops::addition, skills<addable>>::value());
        static_assert(strong_details::contains_family<ops::access, skills<addable, readable>>::value());
        static_assert(!strong_details::contains_family<ops::addition, skills<readable, scalable<int>>>::value());
        static_assert(!strong_details::contains_family<ops::addition, skills<>>::value());
        static_assert(!strong_details::contains_family<ops::addition, skills<divisible_by<double, double>>>::value());
    }

    SUBCASE("first_level_deps") {
        using namespace example_skills_1;

        static_assert(std::is_same_v<
            strong_details::first_level_deps_t<skills<>, skill_a, skill_d>,
            skills<skills<skill_b, skill_c>, skills<>>
        >);
    }

    SUBCASE("verify_v") {
        struct int_wrapper {
            int value;
        };

        // `addable` shouldn't accept `int_wrapper`
        static_assert(!strong_details::verify_skill_v<int_wrapper, addable>);

        // `printable` should accept `int_wrapper`
        static_assert(strong_details::verify_skill_v<int_wrapper, printable<"m">>);

        static_assert(strong_details::verify_v<int, skills<printable<"m">, readable>>);

        // These shouldn't be accepted because of `addable` and `scalable` respectively.
        static_assert(!strong_details::verify_v<int_wrapper, skills<printable<"m">, readable, addable>>);
        static_assert(!strong_details::verify_v<int_wrapper, skills<printable<"m">, readable, scalable<double>>>);
    }
}

TEST_CASE("has_family_v") {
    using meters = strong<double, struct meters_tag, readable, skills<addable, skills<scalable<double>>>>;

    static_assert(has_family_v<meters, ops::access>);
    static_assert(has_family_v<meters, ops::scaling>);
    static_assert(!has_family_v<meters, ops::hashing>);
    static_assert(!has_family_v<meters, ops::equality>);
}

TEST_CASE("is_strong_v") {
    using meters = strong<double, struct meters_tag, readable, skills<addable, skills<scalable<double>>>>;
    using seconds = strong<double, struct seconds_tag, readable, skills<addable, skills<scalable<double>>>>;

    static_assert(is_strong_v<meters>);
    static_assert(is_strong_v<seconds>);
    static_assert(!is_strong_v<int>);
    static_assert(!is_strong_v<float>);
}

TEST_CASE("strong is trivially copyable when T is trivially copyable") {
    // `strong` instatiated with trivially copyable types
    static_assert(std::is_trivially_copyable_v<int>);
    static_assert(std::is_trivially_copyable_v<strong<int, struct meters_tag>>);

    static_assert(std::is_trivially_copyable_v<std::size_t>);
    static_assert(std::is_trivially_copyable_v<strong<std::size_t, struct meters_tag>>);

    // `strong` instatiated with non-trivially copyable types
    static_assert(!std::is_trivially_copyable_v<std::string>);
    static_assert(!std::is_trivially_copyable_v<strong<std::string, struct car_plate_tag>>);

    static_assert(!std::is_trivially_copyable_v<std::vector<int>>);
    static_assert(!std::is_trivially_copyable_v<strong<std::vector<int>, struct grade_list_tag>>);
}

TEST_CASE("size of strong is the same as raw type for all built-in skills") {
    using with_skills_pt_1 = strong<double,
        struct skills_pt_1_tag,
        readable,
        addable,
        scalable<double>,
        equality,
        ordered,
        printable<"placeholder">,
        hashable,
        convertible_to<int>
    >;

    using with_skills_pt_2 = strong<double,
        struct skills_pt_2_tag,
        divisible_by<double, double>
    >;

    [[maybe_unused]] with_skills_pt_1 sk1;
    [[maybe_unused]] with_skills_pt_2 sk2;
    static_assert(sizeof(sk1) == sizeof(double));
    static_assert(sizeof(sk2) == sizeof(double));
}

TEST_CASE("flatten_t preserves skill order") {
    struct A;
    struct B;
    struct C;
    struct D;
    struct E;
    struct F;
    struct G;
    struct H;
    struct I;
    struct J;

    using list =
        skills<A, skills<B, C>, D,
               skills<E, skills<skills<F, G>>, H, skills<I, skills<J>>>>;

    static_assert(std::is_same_v<strong_details::flatten_t<list>,
                                 skills<A, B, C, D, E, F, G, H, I, J>>);
}

TEST_CASE("add_deps_t processes skills in the correct order") {
    struct A;
    struct B;
    struct C;
    struct D;
    struct E;
    struct F;
    struct G;

    struct A { using needs = skills<B, G>; };
    struct B { using needs = C; };

    struct D { using needs = E; };
    struct E { using needs = F; };

    static_assert(std::is_same_v<strong_details::add_deps_t<skills<A, B, D, E>>,
                                 skills<A, B, D, E, G, C, F>>);
}

TEST_CASE("strong supports cyclic dependencies") {
    using namespace example_skills_2;

    using even_odd = strong<int, struct even_odd_tag, even_check, odd_check>;
    even_odd eo;

    CHECK(eo.is_even(50));
    CHECK(eo.is_even(20));
    CHECK(!eo.is_even(25));
    CHECK(!eo.is_even(13));

    CHECK(!eo.is_odd(50));
    CHECK(!eo.is_odd(20));
    CHECK(eo.is_odd(25));
    CHECK(eo.is_odd(13));
}
