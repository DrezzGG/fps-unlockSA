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

    // CShadowCamera::Create receives a power-of-two exponent, not pixels.
    // 9 means 512x512, 8 means 256x256, and 4 means 16x16.
    assert(booster::ScaleShadowResolutionPower(9, 100) == 9);
    assert(booster::ScaleShadowResolutionPower(9, 75) == 9);
    assert(booster::ScaleShadowResolutionPower(9, 50) == 8);
    assert(booster::ScaleShadowResolutionPower(9, 25) == 7);
    assert(booster::ScaleShadowResolutionPower(9, 0) == 0);
    assert(booster::ScaleShadowResolutionPower(4, 50) == 3);
    assert(booster::ScaleShadowResolutionPower(4, 10) == 1);
    assert(booster::ScaleShadowResolutionPower(0, 50) == 0);
    assert(booster::ScaleShadowResolutionPower(31, 50) == 31);

    return 0;
}
