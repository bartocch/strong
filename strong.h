#ifndef STRONG_H
#define STRONG_H

#include <algorithm>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

template <typename... Skills>
struct skills {};

namespace strong_details {
    /** Satisfied iff values of type `T` are supported by `strong`. */
    template <typename T>
    concept strong_value = (std::is_arithmetic_v<T> ||
                            (std::is_class_v<T> && !std::is_abstract_v<T>) ||
                            std::is_pointer_v<T>) &&
                           !std::is_const_v<T> && !std::is_volatile_v<T>;
} // namespace strong_details

template <strong_details::strong_value T, typename Tag, typename... Skills>
class strong;

namespace strong_details {
    template <typename... S>
    struct is_strong : std::false_type {};

    template <typename... S>
    struct is_strong<strong<S...>> : std::true_type {};


    /** Satisfied iff `Skill` has a using declaration inside called 'family'. */
    template <typename Skill>
    concept has_family_defined = requires { typename Skill::family; };

    /** Satisfied iff `Skill` has a using declaration inside called 'needs'. */
    template <typename Skill>
    concept has_needs_defined = requires { typename Skill::needs; };

    /** Satisfied iff `Skill` has a template inside called `accepts`. */
    template <typename Skill, typename T>
    concept has_accepts_defined = requires { Skill::template accepts<T>; };


    /** Returns the needs of `Skill`. If skill hasn't got any needs, then
     *  returns an empty skill pack instead. */
    template <typename Skill>
    struct needs_or_empty_skill_pack {
        using type = skills<>;
    };

    template <has_needs_defined Skill>
    struct needs_or_empty_skill_pack<Skill> {
        using type = Skill::needs;
    };

    template <typename Skill>
    using needs_or_empty_skill_pack_t = needs_or_empty_skill_pack<Skill>::type;


    /** Returns true if the provided skill list contains a skill from the
     *  specified family. */
    template <typename Family, typename Skill>
    struct contains_family {
        static constexpr bool value() {
            return false;
        }
    };

    template <typename Family, typename Skill, typename... Skills>
    struct contains_family<Family, skills<Skill, Skills...>> {
        static constexpr bool value() {
            if constexpr (has_family_defined<Skill>) {
                if constexpr (std::is_same_v<typename Skill::family, Family>)
                    return true;
            }
            return contains_family<Family, skills<Skills...>>::value();
        }
    };


    /** Returns true if `Skill` has a family and there is a skill with the
     *  same family as `Skill` in the provided skill pack. */
    template <typename Skill, typename SkillPack>
    struct contains_family_of {
        static constexpr bool value = false;
    };

    template <typename Skill, typename SkillPack>
    constexpr bool contains_family_of_v =
        contains_family_of<Skill, SkillPack>::value;

    template <has_family_defined Skill, typename... PackedSkills>
    struct contains_family_of<Skill, skills<PackedSkills...>> {
        static constexpr bool value =
            contains_family<typename Skill::family,
                            skills<PackedSkills...>>::value();
    };


    /** Returns true if skill pack `K` contains `Skill`. */
    template <typename Skill, typename K>
    struct contains_skill {};

    template <typename Skill, typename K>
    constexpr bool contains_skill_v = contains_skill<Skill, K>::value();

    template <typename Skill, typename... Skills>
    struct contains_skill<Skill, skills<Skills...>> {
        static constexpr bool value() {
            return (std::is_same_v<Skill, Skills> || ...);
        }
    };


    template <typename T, typename... S>
    struct recursive_flatten {};

    template <typename... CurrentSkills>
    struct recursive_flatten<skills<CurrentSkills...>> {
        using type = skills<CurrentSkills...>;
    };

    template <typename... CurrentSkills, typename Skill,
              typename... OtherSkills>
    // Don't allow two of the same skills or two skills from the same family to
    // appear on the flattened list.
        requires(!contains_family_of_v<Skill, skills<CurrentSkills...>> &&
                 !contains_skill_v<Skill, skills<CurrentSkills...>>)
    struct recursive_flatten<skills<CurrentSkills...>, Skill, OtherSkills...> {
        // Move `Skills` to the output list and queue the remaining
        // skills and skill packs for processing.
        using type = recursive_flatten<skills<CurrentSkills..., Skill>,
                                       OtherSkills...>::type;
    };

    template <typename... CurrentSkills, typename... PackedSkills,
              typename... OtherSkills>
    struct recursive_flatten<skills<CurrentSkills...>, skills<PackedSkills...>,
                             OtherSkills...> {
        // Unpack `PackedSkills` and queue them for processing together with the
        // remaining skills and skill packs.
        using type = recursive_flatten<skills<CurrentSkills...>,
                                       PackedSkills..., OtherSkills...>::type;
    };


    template <typename T, typename... S>
    struct recursive_add_deps {
        using last_step = T;
    };

    template <typename T, typename... S>
    using recursive_add_deps_t = recursive_add_deps<T, S...>::type;

    template <typename... CurrentSkills>
    struct recursive_add_deps<skills<CurrentSkills...>> {
        using type = skills<CurrentSkills...>; // Base case
    };

    template <typename... CurrentSkills, typename Dep, typename... OtherDeps>
    // Case when there already is a skill from the same family as `Dep`
    // or when `Dep` is already present in `CurrentSkills`.
        requires contains_family_of_v<Dep, skills<CurrentSkills...>> ||
                 contains_skill_v<Dep, skills<CurrentSkills...>>
    struct recursive_add_deps<skills<CurrentSkills...>, Dep, OtherDeps...> {
        // Skip `Dep` from being processed.
        using type =
            recursive_add_deps_t<skills<CurrentSkills...>, OtherDeps...>;
    };

    template <typename... CurrentSkills, typename Dep, typename... OtherDeps>
    // Opposite case to the one above.
        requires(!contains_family_of_v<Dep, skills<CurrentSkills...>> &&
                 !contains_skill_v<Dep, skills<CurrentSkills...>>)
    struct recursive_add_deps<skills<CurrentSkills...>, Dep, OtherDeps...> {
        // Add `Dep` as a dependency. Queue other dependencies for processing.
        // Throw in dependencies of `Dep` last.
        using type =
            recursive_add_deps_t<skills<CurrentSkills..., Dep>, OtherDeps...,
                                 needs_or_empty_skill_pack_t<Dep>>;
    };

    template <typename... CurrentSkills, typename... PackedDeps,
              typename... OtherDeps>
    struct recursive_add_deps<skills<CurrentSkills...>, skills<PackedDeps...>,
                              OtherDeps...> {
        // Unpack `PackedDeps` and queue them for processing together
        // with other dependencies.
        using type = recursive_add_deps_t<skills<CurrentSkills...>,
                                          PackedDeps..., OtherDeps...>;
    };


    /** Builds a list containing dependencies of skills in `S`, starting with
     *  the list provided via `T`.
     *  Dependencies of dependencies are not added to the list. */
    template <typename T, typename... S>
    struct first_level_deps {};

    template <typename T, typename... S>
    using first_level_deps_t = first_level_deps<T, S...>::type;

    template <typename... CurrentDeps>
    struct first_level_deps<skills<CurrentDeps...>> {
        using type = skills<CurrentDeps...>;
    };

    template <typename... CurrentDeps, typename Skill, typename... OtherSkills>
    struct first_level_deps<skills<CurrentDeps...>, Skill, OtherSkills...> {
        using type = first_level_deps_t<
            skills<CurrentDeps..., needs_or_empty_skill_pack_t<Skill>>,
            OtherSkills...>;
    };


    /** Returns the provided skill pack `T`, but with dependencies of each
     *  skill recursively added.
     *  Assuming skill pack `T` has been flattened beforehand. */
    template <typename T>
    struct add_deps {};

    template <typename T>
    using add_deps_t = add_deps<T>::type;

    template <typename... FlatSkills>
    struct add_deps<skills<FlatSkills...>> {
        using type =
            recursive_add_deps_t<skills<FlatSkills...>,
                                 first_level_deps_t<skills<>, FlatSkills...>>;
    };


    /** Flattens the skill packs inside this skill pack.
     *  Preserves the order in which skills appeared on the non-flattened
     *  list. */
    template <typename T>
    struct flatten {};

    template <typename T>
    using flatten_t = flatten<T>::type;

    template <typename... Skills>
    struct flatten<skills<Skills...>> {
        using type = recursive_flatten<skills<>, Skills...>::type;
    };


    /** Returns true if the full list of skills of the provided strong type
     *  includes a skill from the family `F`. */
    template <typename S, typename F>
    struct has_family {};

    template <typename F, typename T, typename Tag, typename... Skills>
    struct has_family<strong<T, Tag, Skills...>, F> {
        constexpr static bool value =
            contains_family<F,
                            add_deps_t<flatten_t<skills<Skills...>>>>::value();
    };


    /** Verifies that values of type `T` are accepted by the provided skill. */
    template <typename T, typename Skill>
    struct verify_skill {
        constexpr static bool value() {
            if constexpr (has_accepts_defined<Skill, T>)
                return Skill::template accepts<T>;
            else
                return true;
        }
    };

    template <typename T, typename Skill>
    constexpr bool verify_skill_v = verify_skill<T, Skill>::value();


    /** Returns true iff values of type `T` are supported by all skills in
     *  skill pack `K`. */
    template <typename T, typename K>
    struct verify {};

    template <typename T, typename K>
    constexpr bool verify_v = verify<T, K>::value;

    template <typename T, typename... Skills>
    struct verify<T, skills<Skills...>> {
        constexpr static bool value = (verify_skill_v<T, Skills> && ...);
    };


    template <typename S, typename SkillPack>
    struct mixin_base_ {};

    template <typename S, typename... Skills>
    struct mixin_base_<S, skills<Skills...>> : Skills::template mixin<S>... {};

    /** A base struct for the `strong` class to inherit skills from. */
    template <typename T, typename Tag, typename... Skills>
        requires(verify_v<T, add_deps_t<flatten_t<skills<Skills...>>>>)
    struct mixin_base : mixin_base_<strong<T, Tag, Skills...>,
                                    add_deps_t<flatten_t<skills<Skills...>>>> {
    };
} // namespace strong_details


template <typename S>
concept is_strong_v = strong_details::is_strong<std::decay_t<S>>::value;

template <typename S>
using underlying_t = S::value_type;

template <typename S, typename F>
constexpr bool has_family_v = strong_details::has_family<S, F>::value;


class skill_access {
public:
    template <is_strong_v S>
    static constexpr underlying_t<S>& get(S& s) {
        return s.value_;
    }

    template <is_strong_v S>
    static constexpr const underlying_t<S>& get(const S& s) {
        return s.value_;
    }

    template <is_strong_v S>
    static constexpr underlying_t<S>&& get(S&& s) {
        return s.value_;
    }
};


template <strong_details::strong_value T, typename Tag, typename... Skills>
class strong : public strong_details::mixin_base<T, Tag, Skills...> {
    T value_;

public:
    friend class skill_access;

    using value_type = T;
    using tag_type = Tag;

    constexpr strong()
        requires std::default_initializable<T>
        : value_() {}

    template <typename... Args>
    constexpr explicit strong(Args&&... args)
        requires(!is_strong_v<Args> && ...)
        : value_(std::forward<Args>(args)...) {}

    constexpr strong(const strong& strong)
        requires(!std::is_trivially_copyable_v<T> && std::copy_constructible<T>)
        : value_(strong.value_) {}

    constexpr strong(strong&& strong) noexcept
        requires(!std::is_trivially_copyable_v<T> && std::move_constructible<T>)
        : value_(std::move(strong.value_)) {}

    constexpr strong& operator=(const strong& other)
        requires(!std::is_trivially_copyable_v<T> && std::copyable<T>) {
        value_ = other.value_;
        return *this;
    }

    constexpr strong& operator=(strong&& other) noexcept
        requires(!std::is_trivially_copyable_v<T> && std::movable<T>) {
        value_ = std::move(other.value_);
        return *this;
    }

    // Constructors for maintaining trivial copyability
    constexpr strong(const strong& strong)
        requires std::is_trivially_copyable_v<T> = default;

    constexpr strong(strong&& strong)
        requires std::is_trivially_copyable_v<T> = default;

    constexpr strong& operator=(const strong& strong)
        requires std::is_trivially_copyable_v<T> = default;

    constexpr strong& operator=(strong&& strong)
        requires std::is_trivially_copyable_v<T> = default;
};


namespace ops {
    struct access {};

    struct addition {};

    struct scaling {};

    struct equality {};

    struct ordering {};

    struct printing {};

    struct hashing {};
} // namespace ops


struct readable {
    using family = ops::access;

    template <typename S>
    struct mixin {
        constexpr const auto& value() const {
            return skill_access::get(static_cast<const S&>(*this));
        }
    };
};


template <auto Op>
struct addable_with {
    using family = ops::addition;

    template <typename T>
    static constexpr bool accepts = requires(const T& a, const T& b) {
        { Op(a, b) } -> std::constructible_from<T>;
    };

    template <typename S>
    struct mixin {
        friend constexpr S operator+(const S& a, const S& b) {
            return S(Op(skill_access::get(a), skill_access::get(b)));
        }

        constexpr S& operator+=(const S& b) {
            auto& self = static_cast<S&>(*this);
            self = self + b;
            return self;
        }
    };
};

using addable = addable_with<std::plus{}>;


template <typename Scalar>
struct scalable {
    using family = ops::scaling;

    template <typename T>
    static constexpr bool accepts = requires(const Scalar& a, const T& b) {
        { a * b } -> std::same_as<T>;
    };

    template <typename S>
    struct mixin {
        friend constexpr S operator*(const S& a, const Scalar& s) {
            return S(skill_access::get(a) * s);
        }

        friend constexpr S operator*(const Scalar& s, const S& a) {
            return S(s * skill_access::get(a));
        }

        friend constexpr S operator/(const S& a, const Scalar& s) {
            return S(skill_access::get(a) / s);
        }

        constexpr S& operator*=(const Scalar& s) {
            auto& self = static_cast<S&>(*this);
            self = self * s;
            return self;
        }

        constexpr S& operator/=(const Scalar& s) {
            auto& self = static_cast<S&>(*this);
            self = self / s;
            return self;
        }
    };
};


template <auto Eq>
struct equality_with {
    using family = ops::equality;

    template <typename S>
    struct mixin {
        friend constexpr bool operator==(const S& a, const S& b) {
            return Eq(skill_access::get(a), skill_access::get(b));
        }
    };
};

using equality = equality_with<std::equal_to{}>;


template <auto Cmp>
struct ordered_with {
    using family = ops::ordering;

    using needs = equality_with<[](const auto& x, const auto& y) {
        return Cmp(x, y) == 0;
    }>;

    template <typename S>
    struct mixin {
        friend constexpr auto operator<=>(const S& a, const S& b) {
            return Cmp(skill_access::get(a), skill_access::get(b));
        }
    };
};

using ordered = ordered_with<std::compare_three_way{}>;


namespace str_literal {
    template <std::size_t N>
    struct FixedString {
        char data[N]{};

        constexpr FixedString(const char (&str)[N]) {
            std::copy_n(str, N, data);
        }
    };
} // namespace str_literal

template <str_literal::FixedString suffix = "">
struct printable {
    using family = ops::printing;

    template <typename S>
    struct mixin {
        friend std::ostream& operator<<(std::ostream& os, const S& s) {
            return os << skill_access::get(s) << suffix.data;
        }
    };
};


template <auto H>
struct hashable_with {
    using family = ops::hashing;

    using needs = equality;

    // value returned by H must be of type size_t or convertible to size_t
    template <typename T>
    static constexpr bool accepts = requires(const T& v) {
        { H(v) } -> std::convertible_to<std::size_t>;
    };

    template <typename S>
    struct mixin {
        friend constexpr std::size_t strong_hash(const S& s) {
            return H(skill_access::get(s));
        }
    };
};

struct default_hash {
    template <typename T>
    constexpr std::size_t operator()(const T& val) const
        requires(requires { std::hash<T>{}(val); }) {
        return std::hash<T>{}(val);
    }
};

using hashable = hashable_with<default_hash{}>;

template <typename S>
    requires is_strong_v<S> && has_family_v<S, ops::hashing>
struct std::hash<S> {
    constexpr std::size_t operator()(const S& s) const {
        return strong_hash(s);
    }
};


template <typename Target, auto Conv = std::identity{}>
struct convertible_to {
    template <typename S>
    struct mixin {
        constexpr explicit operator Target() {
            return Target(Conv(skill_access::get<S>(static_cast<S&>(*this))));
        }
    };
};


template <typename Other, typename Result, auto Op = std::divides{}>
struct divisible_by {
    template <typename S>
    struct mixin {
        constexpr friend Result operator/(const S& a, const Other& other)
            requires(!is_strong_v<Other>) {
            return Result(Op(skill_access::get(a), other));
        }

        constexpr friend Result operator/(const S& a, const Other& b)
            requires is_strong_v<Other> {
            return Result(Op(skill_access::get(a), skill_access::get(b)));
        }
    };
};

#endif // STRONG_H
