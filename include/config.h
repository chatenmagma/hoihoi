#ifndef HOI_CONFIG_H
#define HOI_CONFIG_H

#include <limits.h>
#include <stdint.h>

#define HOI_API extern

#define HOI_INT int64_t
#define HOI_NUM double
#define HOI_STATUS int

#define HOI_TERNARY_NAME    "ter"
#define HOI_INT_NAME        "int"
#define HOI_NUM_NAME        "num"
#define HOI_STR_NAME        "str"

typedef HOI_INT hoi_int_t;
typedef HOI_NUM hoi_num_t;

typedef enum hoi_status_t: HOI_STATUS {
    HOI_OK,

    HOI_ERR = INT_MAX
} hoi_status_t;

typedef enum hoi_ternary_t: uint8_t {
    HOI_TERNARY_LOW,
    HOI_TERNARY_NEUTRAL,
    HOI_TERNARY_HIGH
} hoi_ternary_t;

#define hoi_ternary_add(a, b)   \
    (((a) < (b))? (a): (b))
#define hoi_ternary_or(a, b)    \
    (((a) > (b))? (a): (b))
#define hoi_ternary_not(t)                              \
    ((HOI_TERNARY_NEUTRAL == (t))?                      \
        HOI_TERNARY_NEUTRAL: (HOI_TERNARY_LOW == (t))?  \
            HOI_TERNARY_HIGH: HOI_TERNARY_LOW)

typedef enum hoi_compare_t: uint8_t {
    HOI_COMPARE_LESS,
    HOI_COMPARE_EQUAL,
    HOI_COMPARE_GREATER
} hoi_compare_t;

#define HOI_MODULE_MAIN "__main__"

#define HOI_NUM_RANGE_MIN -5
#define HOI_NUM_RANGE_MAX 255
#define HOI_NUM_RANGE_SIZE 260

#define HOI_MAX_CALLSTACK 255

#ifdef __cplusplus

#include <ostream>

HOI_API const char* hoi_ternary_get_char(hoi_ternary_t ternary);

namespace hoihoi {
    using ternary_t = hoi_ternary_t;
    using int_t = hoi_int_t;
    using num_t = hoi_num_t;
    using compare_t = hoi_compare_t;
    using status_t = hoi_status_t;

    class Value;

    inline std::ostream& operator<<(std::ostream& os, ternary_t ternary) {
        return os << hoi_ternary_get_char(static_cast<hoi_ternary_t>(ternary));
    }
}

#endif

#define HOI_API extern

#endif /* HOI_CONFIG_H */