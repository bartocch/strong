#include "../strong.h"

int main() {
#if CASENO == 1
    using meters = strong<double, struct meters_tag, readable, skills<addable, skills<scalable<double>>>>;
    using seconds = strong<double, struct seconds_tag, readable, skills<addable, skills<scalable<double>>>>;

    // Shouldn't compile:
    // `strong` can only be created from another `strong` only via convertible_to
    seconds sec(10.0);
    meters met(sec);
#elif CASENO == 2
    struct with_val {
        using value_type = int;
        int val = 10;
    };

    // Shouldn't compile:
    // Argument to skill_access::get must be strong
    with_val wv1;
    auto val1 = skill_access::get(wv1);
#elif CASENO == 3
    // Shouldn't compile:
    // divisible_by is on the list twice
    using broken_strong = strong<double, struct meters_tag, divisible_by<double, double>, divisible_by<double, double>>;
    [[maybe_unused]] broken_strong strg(10.0);
#endif
}
