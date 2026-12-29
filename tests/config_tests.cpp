#include "../config_validation.h"

#include <assert.h>
#include <limits.h>

int main()
{
    int value = 0;

    assert(booster::ParseIntStrict("120", value) && value == 120);
    assert(booster::ParseIntStrict("-20", value) && value == -20);
    assert(!booster::ParseIntStrict("", value));
    assert(!booster::ParseIntStrict(" 120", value));
    assert(!booster::ParseIntStrict("120fps", value));
    assert(!booster::ParseIntStrict("999999999999999999999999", value));
    assert(!booster::ParseIntStrict("2147483648", value));
    assert(!booster::ParseIntStrict("-2147483649", value));

    assert(booster::ClampInt(-1, 0, 1) == 0);
    assert(booster::ClampInt(0, 0, 1) == 0);
    assert(booster::ClampInt(1, 0, 1) == 1);
    assert(booster::ClampInt(251, 0, 250) == 250);
    assert(booster::ClampInt(120, 20, 240) == 120);
    assert(booster::ClampInt(INT_MAX, 20, 240) == 240);
    assert(booster::ClampInt(INT_MIN, 20, 240) == 20);

    // The native shadow camera projection stays fixed; only its raster
    // dimensions are scaled by the requested pixel-quality percentage.
    assert(booster::ScaleShadowDimension(512, 100) == 512);
    assert(booster::ScaleShadowDimension(512, 75) == 384);
    assert(booster::ScaleShadowDimension(512, 50) == 256);
    assert(booster::ScaleShadowDimension(512, 25) == 128);
    assert(booster::ScaleShadowDimension(512, 10) == 64);
    assert(booster::ScaleShadowDimension(512, 0) == 64);
    assert(booster::ScaleShadowDimension(128, 30) == 64);
    assert(booster::ScaleShadowDimension(63, 25) == 63);
    assert(booster::ScaleShadowDimension(16, 30) == 16);
    assert(booster::ScaleShadowDimension(3, 25) == 3);
    assert(booster::ScaleShadowDimension(512, 150) == 512);
    assert(booster::ScaleShadowDimension(0, 50) == 0);
    assert(booster::ScaleShadowDimension(-1, 50) == -1);

    // The hook argument is an exponent, not a pixel dimension.
    assert(booster::ScaleShadowResolutionPower(9, 100) == 9);
    assert(booster::ScaleShadowResolutionPower(9, 75) == 8);
    assert(booster::ScaleShadowResolutionPower(9, 50) == 8);
    assert(booster::ScaleShadowResolutionPower(9, 25) == 7);
    assert(booster::ScaleShadowResolutionPower(9, 0) == 6);
    assert(booster::ScaleShadowResolutionPower(6, 0) == 6);
    assert(booster::ScaleShadowResolutionPower(5, 25) == 5);
    assert(booster::ScaleShadowResolutionPower(21, 25) == 21);

    return 0;
}
