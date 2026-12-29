#ifndef DREZZ_BOOSTER_CONFIG_VALIDATION_H
#define DREZZ_BOOSTER_CONFIG_VALIDATION_H

#include <errno.h>
#include <limits.h>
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

// Scale the shadow raster width/height, preserving at least a valid 1-pixel
// raster. A 0% setting therefore selects the minimum valid resolution rather
// than passing an invalid zero size into RenderWare.
inline int ScaleShadowResolution(int resolution, int percent)
{
    if(resolution <= 0) return resolution;
    percent = ClampInt(percent, 0, 100);
    if(percent == 0) return 1;

    const long long scaled = (static_cast<long long>(resolution) * percent + 50) / 100;
    return scaled < 1 ? 1 : static_cast<int>(scaled);
}
}

#endif
