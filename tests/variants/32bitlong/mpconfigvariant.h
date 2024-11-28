#include "../32bit/mpconfigvariant.h"

#define MICROPY_OBJ_REPR (MICROPY_OBJ_REPR_A)

#define UINT_FMT "%u"
#define INT_FMT "%d"

// Select implementation using long, because long isn't the same as int so this is going
// to verify we have all needed type conversions.
typedef long int mp_int_t;
typedef long unsigned int mp_uint_t;
typedef long mp_off_t;

