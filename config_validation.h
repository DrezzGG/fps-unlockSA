#ifndef DREZZ_BOOSTER_CONFIG_VALIDATION_H
#define DREZZ_BOOSTER_CONFIG_VALIDATION_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

namespace booster
{
inline bool ParseIntStrict(const char* text, int& value)
{
    if(!text || !text[0]) return false;

    const char* digits = text;
    if(*digits == '+' || *digits == '-') ++digits;
    if(!*digits) return false;
    for(const char* current = digits; *current; ++current)
    {
        if(*current < '0' || *current > '9') return false;
    }

    errno = 0;
    char* end = 0;
    const long parsed = strtol(text, &end, 10);
    if(errno == ERANGE || end == text || *end != '\0' ||
       parsed < INT_MIN || parsed > INT_MAX)
        return false;

    value = static_cast<int>(parsed);
    return true;
}

inline int ClampInt(int value, int minimum, int maximum)
{
    if(value < minimum) return minimum;
    if(value > maximum) return maximum;
    return value;
}

// Scale only useful shadow-map dimensions. Small auxiliary rasters
// (for example 16x16 helper textures) must retain their native dimensions.
// Keep scaled shadow maps at least 64 texels wide/high; tiny RenderWare
// rasters are not safe targets for this quality control.
inline int ScaleShadowDimension(int dimension, int percent)
{
    if(dimension < 64) return dimension;
    percent = ClampInt(percent, 0, 100);
    const long long scaled =
        (static_cast<long long>(dimension) * percent + 50) / 100;
    return scaled < 64 ? 64 : static_cast<int>(scaled);
}

// CShadowCamera::Create takes a base-2 resolution exponent (9 = 512x512).
// Reduce the exponent instead of mutating an allocated RenderWare raster;
// keep auxiliary/small shadow rasters and the camera projection untouched.
inline int ScaleShadowResolutionPower(int power, int percent)
{
    if(power < 6 || power > 20) return power;
    percent = ClampInt(percent, 0, 100);
    if(percent >= 100) return power;

    const int64_t originalPixels = static_cast<int64_t>(1) << power;
    const int64_t targetPixels = originalPixels * percent / 100;
    int scaledPower = power;
    while(scaledPower > 6 &&
          (static_cast<int64_t>(1) << scaledPower) > targetPixels)
        --scaledPower;
    return scaledPower;
}

}

#endif
