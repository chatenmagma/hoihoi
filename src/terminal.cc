#include "terminal.hh"

#include <charconv>

using namespace hoihoi;
using namespace std;

bool ClusterTerminal::equals(const ObjectPtr &other) const {
    return (other->get_signed() == get_signed()) && equals_inside(other);
}

bool ClusterTerminal::equals_inside(const ObjectPtr &other) const {
    if(this == other.get()) return true;

    ClusterTerminal* other_terminal = dynamic_cast<ClusterTerminal*>(other.get());

    if(!other_terminal || (other_terminal->value.index() != value.index())) return false;
    if(holds_alternative<StringPtr>(value))
        return *std::get<StringPtr>(value) == *std::get<StringPtr>(other_terminal->value);

    return value == other_terminal->value;
}

string ClusterTerminal::to_string() const {
    return ((get_signed() == HOI_TERNARY_LOW)? "-|": "") + visit([](auto&& v) -> string {
        using T = decay_t<decltype(v)>;

        if constexpr (is_same_v<T, StringPtr>) {
            return *v;
        } else if constexpr (is_same_v<T, ternary_t>) {
            return hoi_ternary_get_char(static_cast<hoi_ternary_t>(v));
        } else if constexpr (is_same_v<T, int_t>) {
            return std::to_string(v);
        } else if constexpr (is_same_v<T, num_t>) {
            std::array<char, 64> buffer;

            auto[ptr, ec] = std::to_chars(
                buffer.data(),
                buffer.data() + buffer.size(),
                v,
                std::chars_format::general
            );
            if(ec != errc{})
                return "NaN";

            return std::string(buffer.data(), ptr);
        }

        return "None";
    }, value) + ((get_signed() == HOI_TERNARY_LOW)? "|": "");
}

size_t ClusterTerminal::hash() const {
    size_t seed = std::hash<bool>{}(negative);

    return visit([seed](auto&& v) -> size_t {
        using T = decay_t<decltype(v)>;

        if constexpr (is_same_v<T, StringPtr>) {
            return seed ^ std::hash<string>{}(*v) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
        }

        return seed ^ std::hash<T>{}(v) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    }, value);
}
