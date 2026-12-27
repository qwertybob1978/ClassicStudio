/* The projection of the road of Sunset Circuit. */
#include "track_data.hpp"

namespace race
{

#ifdef RACE_REDUCED
/* 16-bit arithmetic only: dx and offset are the heading and the lateral offset of the road at one
 * sixteenth and one eighth of the scale of the full version. */
void World::project()
{
    int j, s = player_.segment;
    unsigned short limit = (unsigned short)(segment_length(s) - player_.off), z;
    short dx = 0, offset = 0, dz, kc;
    for (j = 0; j < BANDS; ++j) {
        Slice &slice = road_[j];
        z = depth_[j];
        while (z >= limit) {
            s = s + 1 >= TRK_SEGMENTS ? 0 : s + 1;
            limit = (unsigned short)(limit + segment_length(s));
        }
        dz = (short)(step_[j] >> 4);
        dx = (short)(dx + trk_curve[s] * dz);
        offset = (short)(offset + (short)((dx >> 5) * dz));
        if (offset > 7500) {
            offset = 7500;
        }
        if (offset < -7500) {
            offset = -7500;
        }
        kc = (short)(LINES - j * BAND - BAND / 2);
        slice.center = (short)(128 - (short)(((player_.x >> 4) * slice.half_width) >> 6) +
                               (short)((offset * kc) >> 7));
        slice.parity = (unsigned char)(((player_.pos + z) >> 5) & 1);
    }
}
#else
void World::project()
{
    int j, s = player_.segment;
    unsigned long limit = (unsigned long)segment_length(s) - player_.off, z;
    long dx = 0, offset = 0, dz, kc, lift;
    long height = 0;
    short lowest = LINES + HORIZON, top;
    for (j = 0; j < BANDS; ++j) {
        Slice &slice = road_[j];
        z = depth_[j];
        while (z >= limit) {
            s = s + 1 >= TRK_SEGMENTS ? 0 : s + 1;
            limit += segment_length(s);
        }
        dz = (long)step_[j];
        dx += (long)trk_curve[s] * dz;
        offset += (dx * dz) >> 10;
        height += (long)trk_hill[s] * dz;
        kc = LINES - (long)j * BAND - BAND / 2;
        lift = (height * kc) >> 13;
        if (lift > 16) {
            lift = 16;
        }
        if (lift < -14) {
            lift = -14;
        }
        top = (short)(HORIZON + LINES - (j + 1) * BAND - lift);
        slice.center = (short)(128 - (short)(((long)player_.x * slice.half_width) >> 10) +
                               (short)((offset * kc) >> 10));
        slice.parity = (unsigned char)(((player_.pos + (unsigned short)z) >> 5) & 1);
        if (top >= lowest) {
            slice.parity |= 2;
            slice.top = slice.bottom = lowest;
        } else {
            slice.bottom = lowest;
            slice.top = top;
            lowest = top;
        }
    }
}
#endif

int World::screen(unsigned short distance, short lat, short &x, short &y) const
{
    short kc, j;
    if (distance < depth_[0] || distance >= DRAW_DISTANCE) {
        return 0;
    }
    kc = (short)(ZK / distance);
    j = (short)((LINES - kc) / BAND);
    if (j >= BANDS) {
        j = BANDS - 1;
    }
    if (j < 0) {
        j = 0;
    }
#ifdef RACE_REDUCED
    x = (short)(road_[j].center +
                lat * (short)((kc * ((128 * TRK_ROAD_WIDTH / 100))) / LINES) / 100);
    y = (short)(HORIZON + kc);
#else
    if (road_[j].parity & 2) {
        return 0;
    }
    x = (short)(road_[j].center + (long)lat * road_[j].half_width / 100);
    y = road_[j].bottom;
#endif
    return (unsigned char)kc;
}

} // namespace race
