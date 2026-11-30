#pragma once
#include <cmath>

// Pure math (no game code) so it can be unit tested.
//
// Every frame:
//   1. BEFORE the game updates: put the button back (restore)
//   2. The game runs animations/layouts on the original position
//   3. AFTER: add the user's offset (apply), then the frame is drawn
// This way the offset can never stack up.
namespace layoutmath {

    struct Vec {
        float x = 0.f;
        float y = 0.f;
    };

    struct Track {
        Vec base;    // where the game wants it
        Vec applied; // last position written by the mod
    };

    inline bool same(float a, float b) {
        return std::fabs(a - b) < 0.001f;
    }

    // current = button position now. Returns the position to set.
    inline Vec apply(Track& t, Vec current, Vec offset) {
        // an axis changed by the game becomes the new base
        if (!same(current.x, t.applied.x)) t.base.x = current.x;
        if (!same(current.y, t.applied.y)) t.base.y = current.y;
        t.applied = { t.base.x + offset.x, t.base.y + offset.y };
        return t.applied;
    }

    inline Vec restore(Track& t, Vec current) {
        Vec result = current;
        if (same(current.x, t.applied.x)) result.x = t.base.x;
        if (same(current.y, t.applied.y)) result.y = t.base.y;
        t.base = result;
        t.applied = result;
        return result;
    }

    // current base position, even if the game just moved the button
    inline Vec currentBase(Track const& t, Vec current) {
        return {
            same(current.x, t.applied.x) ? t.base.x : current.x,
            same(current.y, t.applied.y) ? t.base.y : current.y,
        };
    }

    inline float snap(float value, float grid) {
        return grid > 0.f ? std::round(value / grid) * grid : value;
    }
}
