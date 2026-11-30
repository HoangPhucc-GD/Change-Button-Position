#pragma once
#include <cmath>

// Phan toan thuan tuy (khong phu thuoc game) de de kiem thu.
//
// Y tuong: moi frame
//   1. TRUOC khi game cap nhat: tra nut ve vi tri goc (restore)
//   2. Game chay (animation, layout...) tren vi tri goc
//   3. SAU do: cong do lech cua nguoi dung (apply), roi moi ve len man hinh
// Nho vay do lech khong bao gio bi cong don.
namespace layoutmath {

    struct Vec {
        float x = 0.f;
        float y = 0.f;
    };

    struct Track {
        Vec base;    // vi tri ma game muon
        Vec applied; // vi tri gan nhat do mod ghi
    };

    inline bool same(float a, float b) {
        return std::fabs(a - b) < 0.001f;
    }

    // current = vi tri hien tai cua nut. Tra ve vi tri moi can dat.
    inline Vec apply(Track& t, Vec current, Vec offset) {
        // Truc nao bi game doi thi lay gia tri moi lam goc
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

    // vi tri goc hien tai, ke ca khi game vua di chuyen nut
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
