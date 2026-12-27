/* Controls to the games' input ports (MAME's taito_z.cpp input definitions). BSD-3-Clause. */
#include "input.h"
#include <math.h>

void tz_input_apply(tz_machine *m, const tz_controls *c)
{
    int st = (int)(0x80 + c->steer * 0x60);
    if (st < 0x20) st = 0x20; if (st > 0xe0) st = 0xe0;
    switch (m->game) {
    case TZ_CHASEHQ: case TZ_SCI: {
        bool coin_high = m->game == TZ_CHASEHQ;            /* Chase H.Q.'s coin inputs are active high */
        u8 in0 = 0xff, in1 = 0xff;
        if (coin_high) { in0 &= ~0x0c; if (c->coin) in0 |= 0x04; } else if (c->coin) in0 &= ~0x04;
        if (c->service) in0 &= ~0x10;
        if (c->brake) in0 &= ~0x20;
        if (m->game == TZ_SCI && c->fire) in0 &= ~0x02;
        if (c->turbo) in1 &= ~0x01;
        if (c->start) in1 &= ~0x08;
        if (!c->low_gear) in1 &= ~0x10;                 /* the shifter: a cleared bit is high gear */
        if (c->gas) in1 &= ~0x20;
        m->in0 = in0; m->in1 = in1; m->steer = (u8)st;
        break;
    }
    case TZ_OTHUNDER: {
        u8 in0 = 0xff, in2 = 0xff;
        if (c->coin) in0 &= ~0x08;
        if (c->service) in0 &= ~0x10;
        if (c->start) in0 &= ~0x40;
        if (c->start2) in0 &= ~0x80;
        if (c->trig[0]) in2 &= ~0x01;
        if (c->trig[1]) in2 &= ~0x02;
        if (c->bomb[0]) in2 &= ~0x04;
        if (c->bomb[1]) in2 &= ~0x08;
        m->in0 = in0; m->in2 = in2;
        for (int i = 0; i < 2; i++) { m->gun_x[i] = c->gun_x[i]; m->gun_y[i] = c->gun_y[i]; }
        break;
    }
    case TZ_BSHARK: {           /* the stick as the ADC reads it: gun_x/gun_y[0] (X reversed: 0x35 right .. 0xcc left; Y 0x32 up .. 0xd5 down) */
        u8 in0 = 0xff, in2 = 0xff;
        if (c->coin) in0 &= ~0x02;
        if (c->service) in0 &= ~0x04;
        if (c->start) in2 &= ~0x01;
        if (c->fire || c->trig[0]) in2 &= ~0x40;
        m->in0 = in0; m->in2 = in2;
        m->stick_x = c->gun_x[0]; m->stick_y = c->gun_y[0];
        break;
    }
    case TZ_NIGHTSTR: {
        u8 in0 = 0xff, in2 = 0xff;
        if (c->coin) in0 &= ~0x20;
        if (c->service) in0 &= ~0x40;
        if (c->start) in2 &= ~0x01;
        if (c->fire) in2 &= ~0x40;
        if (c->fire2) in2 &= ~0x80;
        m->in0 = in0; m->in2 = in2;
        int x = (int)(0x80 + c->stick_x * 0x7f), y = (int)(0x80 - c->stick_y * 0x7f);   /* the Y axis is reversed */
        if (x < 0) x = 0; if (x > 255) x = 255; if (y < 0) y = 0; if (y > 255) y = 255;
        m->stick_x = (u8)x; m->stick_y = (u8)y;
        break;
    }
    }
    if (c->test) m->dswa &= ~0x04; else m->dswa |= 0x04;
}

/* adc = a0 + a1 * screen (the 320x240 picture as shown, mirror included): fitted from where bullet sparks land, x 0x20/0x80/0xe0 -> 280/160/40, y 0x20/0x40/0x80 -> 17/47/107 */
float tz_gun_ax0 = 256, tz_gun_ax1 = -0.8f, tz_gun_ay0 = 13.87f, tz_gun_ay1 = 1.0667f;
void tz_gun_adc(float sx, float sy, u8 *ax, u8 *ay)
{
    float x = tz_gun_ax0 + tz_gun_ax1 * sx, y = tz_gun_ay0 + tz_gun_ay1 * sy;
    if (x < 0) x = 0; if (x > 255) x = 255; if (y < 0) y = 0; if (y > 255) y = 255;
    *ax = (u8)(x + 0.5f); *ay = (u8)(y + 0.5f);
}
void tz_gun_screen(u8 ax, u8 ay, float *sx, float *sy) { *sx = (ax - tz_gun_ax0) / tz_gun_ax1; *sy = (ay - tz_gun_ay0) / tz_gun_ay1; }
/* Battle Shark: stick -1..1 (y up = 1) to the ADC's values, inside MAME's ranges */
void tz_bshark_stick(float x, float y, u8 *ax, u8 *ay)
{
    int vx = (int)(0x80 - x * 0x4b + (x < 0 ? 0.5f : -0.5f) * 0), vy = (int)(y > 0 ? 0x80 - y * 0x4e : 0x80 - y * 0x55);
    if (vx < 0x35) vx = 0x35; if (vx > 0xcc) vx = 0xcc; if (vy < 0x32) vy = 0x32; if (vy > 0xd5) vy = 0xd5;
    *ax = (u8)vx; *ay = (u8)vy;
}

/* Battle Shark: the stick value that puts the game's sight centre on picture pixel (tx, ty) (n3ds/main.c bsh_controls
   says how it was measured). The game moves its sight towards where the stick points at a limited speed, so the
   real position (RAM 0x10ddae/b0) is read every frame, and only once it has stood still 8 frames (it moves in jumps with pauses) is half the error
   left added to an offset (at most 6 stick steps). */
void tz_bshark_aim(tz_machine *m, float tx, float ty, u8 *ax_out, u8 *ay_out)
{
    static float bx, by, lx = -999, ly = -999; static int px = -999, py = -999, still;
    float gx = 287 - tx, gy = ty - 23;
    if (fabsf(tx - lx) > 24 || fabsf(ty - ly) > 24) bx = by = 0;          /* a new place: its own offset (the error changes along the screen) */
    if (fabsf(tx - lx) > 0.5f || fabsf(ty - ly) > 0.5f) { lx = tx; ly = ty; }
    int sx = (s16)m->ram_a[0xddae >> 1], sy = (s16)m->ram_a[0xddb0 >> 1];
    if (sx == px && sy == py) { if (still < 1000) still++; } else { still = 0; px = sx; py = sy; }
    if (still >= 8 && still % 4 == 0 && sx >= -30 && sx <= 290 && sy >= -20 && sy <= 215) {
        float ex = gx - sx, ey = gy - sy;
        if (fabsf(ex) >= 2 && gx > -24 && gx < 278) bx += ex / 2.83f * 0.5f;
        if (fabsf(ey) >= 2 && gy > -15 && gy < 210) by += ey / 2.45f * 0.5f;
        if (bx > 6) bx = 6; if (bx < -6) bx = -6; if (by > 6) by = 6; if (by < -6) by = -6;
    }
    float ax = 0x80 + (gx - 131) / 2.83f + bx, ay = 0x80 + (gy - 91) / (gy < 91 ? 2.5f : 2.4f) + by;
    if (ax < 0x35) ax = 0x35; if (ax > 0xcc) ax = 0xcc; if (ay < 0x32) ay = 0x32; if (ay > 0xd5) ay = 0xd5;
    *ax_out = (u8)(ax + 0.5f); *ay_out = (u8)(ay + 0.5f);
}
