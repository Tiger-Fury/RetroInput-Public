#include "Games/Torrente3/AimMath.h"
#include <cassert>
#include <limits>
#include <cstdio>
using namespace Combat;
AimCorrection Aim(AimVector target, float dt=1.f/60, float scale=.2f) {
    return TrackTarget({1,0,0}, {0,1,0}, {0,0,1}, {0,0,0}, target, dt, scale);
}
int main() {
    assert(Aim({0,0,10}).x==0 && Aim({0,0,10}).y==0);
    assert(Aim({10,0,10}).x<0 && Aim({-10,0,10}).x>0);
    assert(Aim({0,10,10}).y<0 && Aim({0,-10,10}).y>0);
    assert(std::abs(Aim({1,0,-10}).x)<=12);
    assert(Aim({0,0,0}).x==0);
    assert(Aim({1,0,1},0).x==0 && Aim({1,0,1},1.f/60,0).x==0);
    assert(Aim({std::numeric_limits<float>::quiet_NaN(),0,1}).x==0);
    assert(Aim({1,0,10},10).x==Aim({1,0,10},.05f).x);
    // Closed-loop yaw: integrate the requested angular change into the camera
    // and check convergence without reversing around a stationary target.
    constexpr float rad=.01745329252f;
    for (float dt : {1.f/30,1.f/60,1.f/144}) {
        float angle=0, previousError=70;
        for(int i=0;i<int(4/dt);++i) {
            const float c=std::cos(angle*rad), s=std::sin(angle*rad);
            auto a=TrackTarget({c,0,-s},{0,1,0},{s,0,c},{0,0,0},
                {std::sin(70*rad)*10,0,std::cos(70*rad)*10},dt,.2f);
            angle-=a.x*.2f; // Native response measured from manual RS capture.
            const float error=70-angle;
            assert(error>=-.001f && error<=previousError+.001f);
            previousError=error;
        }
        assert(previousError<.26f);
    }
    // A rotated world basis gives the same correction as camera-local input.
    auto rotated=TrackTarget({0,0,-1},{0,1,0},{1,0,0},{10,0,10},{20,0,0},1.f/60,.2f);
    assert(std::abs(rotated.x-Aim({10,0,10}).x)<.0001f);
    // Actual camera basis before/after positive input 8.824321 at 4451/4469ms
    // in pc-camera-calibration-20261204-041308.jsonl. Positive counts moved
    // forward toward NEGATIVE local right; this catches the withdrawn sign.
    const AimVector right{-.98802257f,0,-.15430917f};
    const AimVector forward{.15165395f,-.18471146f,-.97102153f};
    const AimVector after{.19038966f,-.18466914f,-.9641831f};
    assert(Dot(after,right)<-.02f);
    auto measured=TrackTarget(right,{.028502671f,.9827928f,-.18249908f},
        forward,{0,0,0},after, .018f,.186f);
    assert(measured.x>0); // Same direction as the observed positive input.
    // Pitch convergence uses the independently observed negative Y response.
    for(float dt : {1.f/30,1.f/60,1.f/144}) {
        float pitch=0;
        for(int i=0;i<int(4/dt);++i) {
            float c=std::cos(pitch*rad),s=std::sin(pitch*rad);
            auto a=TrackTarget({1,0,0},{0,c,-s},{0,s,c},{0,0,0},
                {0,std::sin(25*rad)*10,std::cos(25*rad)*10},dt,.2f);
            pitch-=a.y*.2f;
            assert(pitch<=25.001f);
        }
        assert(25-pitch<.26f);
    }
    // Native crosshair capture: up/depth=132.346578/945.333070=.139999945.
    // A target already on that ray requires no correction, while a centred
    // target requires lowering the camera to compensate for the high reticle.
    auto reticle=TrackTarget({1,0,0},{0,1,0},{0,0,1},{0,0,0},
        {0,132.346578f,945.333070f},1.f/60,.2f,.14f);
    assert(reticle.x==0 && reticle.y==0);
    auto centre=TrackTarget({1,0,0},{0,1,0},{0,0,1},{0,0,0},{0,0,100},1.f/60,.2f,.14f);
    assert(centre.y>0);
    for(float dt : {1.f/30,1.f/60,1.f/144}) {
        float pitch=0;
        for(int i=0;i<int(4/dt);++i) {
            float c=std::cos(pitch*rad),s=std::sin(pitch*rad);
            auto a=TrackTarget({1,0,0},{0,c,-s},{0,s,c},{0,0,0},{0,0,100},dt,.2f,.14f);
            pitch-=a.y*.2f;
        }
        assert(std::abs(pitch+std::atan(.14f)/rad)<.26f);
    }
    std::puts("Aim math: captured response, native reticle offset, bounds and convergence passed.");
}
