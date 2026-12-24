#ifndef MACROS_H
#define MACROS_H

// Math helpers shared with the Pilotwings 64 decompilation (MIT, see docs/THIRD_PARTY.md).

#define UV_PI   3.1415927f
#define UV_PI_2 1.5707963f // PI/2
#define UV_PI_4 0.7853982f // PI/4

#define ROUNDF(val) (s32)(((val) >= 0.0f) ? ((val) + 0.5f) : ((val) - 0.5f))

#define SQ(x) ((x) * (x))

#define FABS(x) (0.0f < (x) ? ((x)) : (-(x)))

#define ARRAY_COUNT(arr) (s32)(sizeof(arr) / sizeof(arr[0]))

#endif
