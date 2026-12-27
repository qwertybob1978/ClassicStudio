/* Ridgefall: the drawing. */
#include "paint.hpp"

namespace ridge
{

namespace
{

void colour(unsigned char *out, const unsigned char *base, int level, int light)
{
    int i;
    for (i = 0; i < 3; ++i) {
        long v = static_cast<long>(base[i]) * level * light / (256L * 100);
        out[i] = static_cast<unsigned char>(v > 255 ? 255 : v);
    }
}

} // namespace

unsigned char RT_FAR *Painter::at(int x, int y) const
{
    return view_.pixels + static_cast<unsigned>(y) * static_cast<unsigned>(view_.width) + x;
}

void Painter::text(int x, int y, const char *s, int colour)
{
    for (; *s && x + 8 <= view_.width; ++s, x += 8) {
        const unsigned char *glyph = ridge_font + (*s & 127) * 8;
        int row, bit;
        for (row = 0; row < 8 && y + row < view_.height; ++row) {
            for (bit = 0; bit < 8; ++bit) {
                if (glyph[row] & (0x80 >> bit)) {
                    *at(x + bit, y + row) = static_cast<unsigned char>(colour);
                }
            }
        }
    }
}

void Painter::number(int x, int y, const char *label, long value, int colour)
{
    char line[24], digits[10];
    int n = 0, d = 0;
    while (*label && n < 12) {
        line[n++] = *label++;
    }
    if (value < 0) {
        value = 0;
    }
    do {
        digits[d++] = static_cast<char>('0' + static_cast<int>(value % 10));
        value /= 10;
    } while (value && d < 9);
    while (d) {
        line[n++] = digits[--d];
    }
    line[n] = 0;
    text(x, y, line, colour);
}

void Painter::box(int x, int y, int width, int height, int colour)
{
    int row, i;
    for (row = y; row < y + height; ++row) {
        unsigned char RT_FAR *out = at(x, row);
        for (i = 0; i < width; ++i) {
            out[i] = static_cast<unsigned char>(colour);
        }
    }
}

/* The overhead map: the ground colours, the turrets, the beacon and you. */
void Painter::overhead_map(const Game &game, const rt_map &map)
{
    int side = view_.height - 40, i, x, y;
    int left, top = 20;
    if (side > view_.width) {
        side = view_.width;
    }
    left = (view_.width - side) / 2;
    for (y = 0; y < side; ++y) {
        unsigned char RT_FAR *out = at(left, top + y);
        unsigned int row =
            static_cast<unsigned>(static_cast<long>(y) * map.size / side) *
            static_cast<unsigned>(map.size);
        for (x = 0; x < side; ++x) {
            unsigned char s =
                map.surface[row + static_cast<unsigned>(static_cast<long>(x) * map.size / side)];
            out[x] = static_cast<unsigned char>(16 + ((s >> 5) - 1) * 32 + (s & 31));
        }
    }
    for (i = -1; i < game.things(); ++i) {
        unsigned short tx = i < 0 ? game.x() : game.thing(i).x;
        unsigned short ty = i < 0 ? game.y() : game.thing(i).y;
        if (i >= 0 && (!game.thing(i).alive || (game.thing(i).type != OBJECT_TARGET &&
                                                game.thing(i).type != OBJECT_EXTRACTION))) {
            continue;
        }
        x = static_cast<int>(static_cast<long>((tx >> 8) & (map.size - 1)) * side / map.size) + left;
        y = static_cast<int>(static_cast<long>((ty >> 8) & (map.size - 1)) * side / map.size) + top;
        box(x > left ? x - 1 : x, y > top ? y - 1 : y, 3, 3,
            i < 0 ? WHITE : game.thing(i).type == OBJECT_TARGET ? 2 : 7);
    }
}

void Painter::weapon(const Game &game)
{
    const ridge_picture *p = &ridge_pictures[PIC_WEAPON + game.weapon()];
    int scale = view_.height >= 150 ? 2 : 1;
    int wide = p->width * scale * view_.width / (view_.height * 8 / 5);
    int tall = p->height * scale, left = view_.width / 2;
    int top = view_.height - tall - 10 + (game.flash() ? 3 : 0), x, y;
    for (y = 0; y < tall; ++y) {
        for (x = 0; x < wide && left + x < view_.width; ++x) {
            unsigned char c = ridge_pixels[p->offset + (y / scale) * p->width + x * p->width / wide];
            if (c != SPRITE_KEY && top + y >= 0 && top + y < view_.height) {
                *at(left + x, top + y) = c;
            }
        }
    }
}

/* Billboards, far ones first. */
void Painter::things(const Game &game, const rt_map &map, const rt_camera &camera)
{
    static int order[THINGS];
    static long depth[THINGS];
    int i, j, count = 0, c = rt_cos(game.angle()), s = rt_sin(game.angle());
    for (i = 0; i < game.things(); ++i) {
        const Thing &t = game.thing(i);
        long d;
        if (!t.alive) {
            continue;
        }
        d = static_cast<long>(static_cast<short>(t.x - game.x())) * c +
            static_cast<long>(static_cast<short>(t.y - game.y())) * s;
        for (j = count++; j > 0 && depth[j - 1] < d; --j) {
            depth[j] = depth[j - 1];
            order[j] = order[j - 1];
        }
        depth[j] = d;
        order[j] = i;
    }
    for (i = 0; i < count; ++i) {
        const Thing &t = game.thing(order[i]);
        const ridge_picture *p = &ridge_pictures[t.picture];
        int base = rt_ground(&map, t.x, t.y) + (t.type == OBJECT_DRONE ? 6 : 0);
        rt_billboard(&view_, &camera, t.x, t.y, base, ridge_pixels + p->offset, p->width, p->height,
                     p->tall, SPRITE_KEY);
    }
    if (game.grenade().live) {
        const ridge_picture *p = &ridge_pictures[PIC_GRENADE];
        rt_billboard(&view_, &camera, game.grenade().x, game.grenade().y, game.grenade_height() / 16,
                     ridge_pixels + p->offset, p->width, p->height, p->tall, SPRITE_KEY);
    }
    if (game.mine().live) {
        const ridge_picture *p = &ridge_pictures[PIC_MINE];
        rt_billboard(&view_, &camera, game.mine().x, game.mine().y,
                     rt_ground(&map, game.mine().x, game.mine().y), ridge_pixels + p->offset,
                     p->width, p->height, p->tall, SPRITE_KEY);
    }
}

/* One line, or two on a narrow view. */
void Painter::message(const char *words)
{
    int length = 0;
    while (words[length]) {
        ++length;
    }
    if (length * 8 <= view_.width) {
        text((view_.width - length * 8) / 2, 2, words, 7);
    } else {
        char half[41];
        int cut = view_.width / 8, n;
        if (cut > 40) {
            cut = 40;
        }
        while (cut > 0 && words[cut] != ' ') {
            --cut;
        }
        for (n = 0; n < cut; ++n) {
            half[n] = words[n];
        }
        half[n] = 0;
        text((view_.width - n * 8) / 2, 2, half, 7);
        text((view_.width - (length - cut - 1) * 8) / 2, 11, words + cut + 1, 7);
    }
}

void Painter::draw(const Game &game, const rt_map &map)
{
    rt_camera camera;
    camera.x = game.x();
    camera.y = game.y();
    camera.angle = game.angle();
    camera.eye = rt_ground(&map, game.x(), game.y()) + ridge_tuning[0].eye;
    camera.horizon =
        view_.height * 2 / 5 +
        static_cast<int>(static_cast<long>(game.look()) * view_.height / 200);
    rt_render(&map, &view_, &camera);
    things(game, map, camera);
    if (game.map_shown()) {
        overhead_map(game, map);
    } else {
        weapon(game);
        box(view_.width / 2 - 2, camera.horizon, 5, 1, WHITE); /* sights */
        box(view_.width / 2, camera.horizon - 3, 1, 7, WHITE);
    }
    /* head-up display */
    box(0, view_.height - 10, view_.width, 10, BLACK);
    {
        int w = view_.width, y = view_.height - 9;
        number(0, y, "H", game.health(), game.hurt() ? 2 : WHITE);
        number(w * 1 / 4, y, game.weapon() == 0 ? "R" : game.weapon() == 1 ? "G" : "M",
               game.ammo(game.weapon()), WHITE);
        number(w / 2, y, "T", game.targets(), 7);
        number(w * 3 / 4, y, "", game.seconds_left(), WHITE);
    }
    if (game.message()) {
        message(game.message());
    }
}

void palette(unsigned char *rgb, int mission, int phase)
{
    int m, s, light = ridge_missions[mission].light;
    for (s = 0; s < 16 * 3; ++s) {
        rgb[s] = ridge_sprite_palette[s];
    }
    for (m = 0; m < 6; ++m) {
        for (s = 0; s < 32; ++s) {
            int shade = s;
            if (m == 0 && s >= 8) {
                shade = 12 + (((s + phase) & 15) < 8 ? (s + phase) & 7 : 7 - ((s + phase) & 7));
            }
            colour(rgb + (16 + m * 32 + s) * 3, ridge_materials + m * 3, 72 + shade * 9, light);
        }
    }
    for (s = 0; s < 32; ++s) {
        int i;
        for (i = 0; i < 3; ++i) {
            rgb[(RT_SKY + s) * 3 + i] = static_cast<unsigned char>(
                (ridge_materials[18 + i] * (31 - s) + ridge_materials[21 + i] * s) / 31 * light /
                100);
        }
    }
}

} // namespace ridge
