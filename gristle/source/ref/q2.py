#!/usr/bin/env python3
# Q2 (2N3906) triangle shaper of the Gristleizer, Ebers-Moll transport model, solved at DC with a damped Newton.
# Emitter: R20 18k to +V. Base: ramp via R19 10k, SHAPE wiper via R17 47k. Collector: R23 27k to -V, R24 47k to the
# IC3C summing node (virtual ground in WAVE position 3).
import numpy as np

VT = 0.02585
IS, BF, BR = 1.41e-15, 180.7, 4.977     # 2N3906, the common SPICE model (Is=1.41f Bf=180.7 Br=4.977)
R17, R19, R20, R23, R24 = 47e3, 10e3, 18e3, 27e3, 47e3

def currents(veb, vcb):
    ef, er = np.exp(min(veb / VT, 200)), np.exp(min(vcb / VT, 200))
    it = IS * (ef - er)
    ie = it + IS / BF * (ef - 1)
    ic = it - IS / BR * (er - 1)
    return ie, ic, ie - ic

def resid(x, ramp, vshp, vp, vn, r24_to=0.0):
    ve, vb, vc = x
    ie, ic, ib = currents(ve - vb, vc - vb)
    return np.array([(vp - ve) / R20 - ie,
                     (ramp - vb) / R19 + (vshp - vb) / R17 + ib,
                     ic - (vc - vn) / R23 - (vc - r24_to) / R24])

def solve(ramp, vshp, vp=9.0, vn=-8.3, guess=None):
    x = np.array(guess if guess is not None else [0.825 * ramp + 0.65, 0.825 * ramp, 0.825 * ramp - 1.0], float)
    for _ in range(200):
        r = resid(x, ramp, vshp, vp, vn)
        J = np.zeros((3, 3))
        for j in range(3):
            h = 1e-6
            d = x.copy(); d[j] += h
            e = x.copy(); e[j] -= h
            J[:, j] = (resid(d, ramp, vshp, vp, vn) - resid(e, ramp, vshp, vp, vn)) / (2 * h)
        J += np.diag([-1e-12, -1e-12, -1e-12])
        dx = np.linalg.solve(J, -r)
        m = np.max(np.abs(dx))
        if m > 0.05: dx *= 0.05 / m          # junction limiting
        x += dx
        if m < 1e-12: break
    assert np.max(np.abs(resid(x, ramp, vshp, vp, vn))) < 1e-9, (ramp, vshp, resid(x, ramp, vshp, vp, vn))
    return x

def curve(vshp, ramps, vp=9.0, vn=-8.3):
    out, g = [], None
    for r in ramps:
        g = solve(r, vshp, vp, vn, g)
        out.append(g[2])
    return np.array(out)

if __name__ == "__main__":
    ramps = np.linspace(-4.2, 3.8, 81)
    for vshp in (0.0, 3.0, 4.0, 4.5, 5.0, 6.0):
        vc = curve(vshp, ramps)
        k = np.argmax(vc)
        print("vshp %.1f: peak at ramp %.2f  vc min/max %.3f %.3f  ends %.3f %.3f" % (vshp, ramps[k], vc.min(), vc.max(), vc[0], vc[-1]))
