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

    assert(booster::ScaleShadowResolution(1024, 100) == 1024);
    assert(booster::ScaleShadowResolution(1024, 75) == 768);
    assert(booster::ScaleShadowResolution(1024, 50) == 512);
    assert(booster::ScaleShadowResolution(1024, 25) == 256);
    assert(booster::ScaleShadowResolution(1024, 0) == 1);
    assert(booster::ScaleShadowResolution(3, 25) == 1);
    assert(booster::ScaleShadowResolution(1024, 150) == 1024);
    assert(booster::ScaleShadowResolution(0, 50) == 0);

    return 0;
}
