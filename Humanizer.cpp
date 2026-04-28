#include "Humanizer.h"
#include "Config.h"
#include <random>
#include <chrono>
#include <cmath>

namespace humanizer {

namespace {

std::mt19937 rng{ std::random_device{}() };

bool   active   = false;
Vec2   start    = {0, 0};
Vec2   end      = {0, 0};
Vec2   ctrlA    = {0, 0};
Vec2   ctrlB    = {0, 0};
float  t        = 0;
float  duration = 0.18f;     // seconds for full path
std::chrono::steady_clock::time_point tStart;
std::chrono::steady_clock::time_point reactionStart;
float  reactionDelay = 0;    // seconds
bool   reactionReady = false;
std::chrono::steady_clock::time_point lastSwitch;
const float kSwitchCooldown = 0.22f;  // seconds between target swaps

float gauss(float mean, float stdev) {
    std::normal_distribution<float> d(mean, stdev);
    return d(rng);
}

float urand(float lo, float hi) {
    std::uniform_real_distribution<float> d(lo, hi);
    return d(rng);
}

Vec2 bezier(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, float u) {
    float iu = 1 - u;
    float a = iu*iu*iu, b = 3*iu*iu*u, c = 3*iu*u*u, d = u*u*u;
    return {
        a*p0.x + b*p1.x + c*p2.x + d*p3.x,
        a*p0.y + b*p1.y + c*p2.y + d*p3.y
    };
}

} // namespace

void Reset() {
    active = false;
    reactionReady = false;
    t = 0;
}

void Begin(Vec2 from, Vec2 to) {
    auto now = std::chrono::steady_clock::now();
    auto sinceLast = std::chrono::duration<float>(now - lastSwitch).count();
    if (sinceLast < kSwitchCooldown && active) return;  // can't switch yet

    start = from; end = to;

    // Two control points, perpendicular jitter for realistic curvature.
    float dx = end.x - start.x, dy = end.y - start.y;
    float len = std::sqrt(dx*dx + dy*dy);
    if (len < 0.001f) len = 0.001f;
    float nx = -dy / len, ny = dx / len;
    float jitterMag = (std::min)(len * 0.18f, 35.0f);
    float j1 = gauss(0, jitterMag * 0.6f);
    float j2 = gauss(0, jitterMag * 0.6f);
    ctrlA = { start.x + dx * 0.33f + nx * j1, start.y + dy * 0.33f + ny * j1 };
    ctrlB = { start.x + dx * 0.66f + nx * j2, start.y + dy * 0.66f + ny * j2 };

    duration = (std::max)(0.08f, len / urand(900.0f, 1400.0f));   // px/sec
    t = 0;

    // Reaction delay -- gaussian around 120ms, clamped 70-220.
    reactionDelay = (std::max)(0.07f, (std::min)(0.22f, gauss(0.120f, 0.035f)));
    reactionStart = now;
    reactionReady = false;

    active = true;
    lastSwitch = now;
}

bool Active() { return active; }

bool ReactionElapsed() {
    if (reactionReady) return true;
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration<float>(now - reactionStart).count() >= reactionDelay) {
        reactionReady = true;
        tStart = now;
    }
    return reactionReady;
}

Vec2 Step(float /*frameDelta*/) {
    if (!active) return {0, 0};
    if (!reactionReady) return start;

    auto now = std::chrono::steady_clock::now();
    float elapsed = std::chrono::duration<float>(now - tStart).count();
    t = (std::min)(1.0f, elapsed / duration);
    Vec2 cur = bezier(start, ctrlA, ctrlB, end, t);
    if (t >= 1.0f) active = false;
    return cur;
}

void NotifyVisibilityLost() {
    Reset();
}

float CurrentMaxStepPx() {
    // Angular velocity cap, in degrees/sec, converted to px/frame at ~60Hz.
    // Real human mouse flicks rarely exceed ~1200 deg/sec; we cap lower for safety.
    float degPerSec = g_cfg.aimMaxDegPerSec;
    float pxPerDeg  = (float)GetSystemMetrics(SM_CXSCREEN) / 90.0f;
    return degPerSec * pxPerDeg / 60.0f;
}

} // namespace humanizer
