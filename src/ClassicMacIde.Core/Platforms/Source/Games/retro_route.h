#ifndef CMS_RETRO_ROUTE_H
#define CMS_RETRO_ROUTE_H

/* Routing on a grid of cells, small enough for 8-bit machines: integers only, no heap, and every buffer is the
 * caller's. Include it in one C file.
 *
 *   retro_route_straight()  the direction of the next step of a straight walk, ignoring walls.
 *   retro_route_begin()     starts a search for the way from every cell to a target cell,
 *   retro_route_spread()    continues it a few cells at a time (a slow processor never stops to think),
 *   retro_route_next()      gives the direction of the next step from a cell, as soon as the search has passed it.
 *
 * Directions are 0 up, 1 right, 2 down, 3 left. The map is one byte per cell, row by row; a cell equal to `wall`
 * cannot be entered and everything else can. Width and height are at most 255 cells.
 *
 * Memory: the field needs RETRO_ROUTE_FIELD_BYTES(cells) bytes (3 bits per cell) and stays valid for as long as the
 * walls do not change. The queue holds the cells at the edge of the search: `size` entries (2 to 255), of which one
 * stays free. Searches that share a queue must run one after the other. A corridor maze is well served by 64 entries;
 * an open field wants about width + height. When the queue is full a cell is left for a later neighbour to add, so a
 * small queue can give a longer way, or leave a cell without one, but never writes outside the buffers. */

#include <string.h>

#define RETRO_ROUTE_HERE 4    /* the cell is the target */
#define RETRO_ROUTE_UNKNOWN 5 /* no way known (yet) */
#define RETRO_ROUTE_FIELD_BYTES(cells) (((cells) + 7) / 8 + ((cells) + 3) / 4)

typedef struct {
    const unsigned char *cells; /* width * height cells */
    unsigned char width, height, wall;
} RetroRouteMap;

typedef struct {
    unsigned char *field;  /* RETRO_ROUTE_FIELD_BYTES(width * height) bytes: who was reached, then 2 bits each */
    unsigned short *queue; /* `size` entries */
    unsigned char size, head, tail, x, y; /* x, y is the target */
} RetroRoute;

static const signed char retro_route_dx[4] = {0, 1, 0, -1};
static const signed char retro_route_dy[4] = {-1, 0, 1, 0};

/* The step of a straight walk from (x, y) to (tx, ty): along the axis with the longer way left, across first. */
static unsigned char retro_route_straight(unsigned char x, unsigned char y, unsigned char tx, unsigned char ty)
{
    unsigned char across = (unsigned char)(tx > x ? tx - x : x - tx);
    unsigned char down = (unsigned char)(ty > y ? ty - y : y - ty);
    if (!across && !down) return RETRO_ROUTE_HERE;
    if (across >= down) return (unsigned char)(tx > x ? 1 : 3);
    return (unsigned char)(ty > y ? 2 : 0);
}

static void retro_route_mark(RetroRoute *route, unsigned short cells, unsigned short cell, unsigned char direction)
{
    route->field[cell >> 3] |= (unsigned char)(1 << (cell & 7));
    route->field[((cells + 7) >> 3) + (cell >> 2)] |= (unsigned char)(direction << ((cell & 3) << 1));
    route->queue[route->tail] = cell;
    route->tail = (unsigned char)(route->tail + 1 == route->size ? 0 : route->tail + 1);
}

/* `field`, `queue` and `size` of the route are set by the caller. The target may not be a wall. */
static void retro_route_begin(RetroRoute *route, const RetroRouteMap *map, unsigned char tx, unsigned char ty)
{
    /* A 255 x 255 grid fits in unsigned 16-bit arithmetic. */
    unsigned short cells = (unsigned short)((unsigned int)map->width * map->height), target;
    memset(route->field, 0, RETRO_ROUTE_FIELD_BYTES(cells));
    route->head = route->tail = 0;
    route->x = tx;
    route->y = ty;
    if (tx < map->width && ty < map->height) {
        target = (unsigned short)((unsigned int)ty * map->width + tx);
        if (map->cells[target] != map->wall)
            retro_route_mark(route, cells, target, 0);
    }
}

/* Takes up to `budget` cells from the edge of the search; returns 1 when the search is over. */
static int retro_route_spread(RetroRoute *route, const RetroRouteMap *map, unsigned char budget)
{
    unsigned short cells = (unsigned short)((unsigned int)map->width * map->height), cell, next;
    unsigned char d, x, y, nx, ny;
    while (budget-- && route->head != route->tail) {
        cell = route->queue[route->head];
        route->head = (unsigned char)(route->head + 1 == route->size ? 0 : route->head + 1);
        x = (unsigned char)(cell % map->width);
        y = (unsigned char)(cell / map->width);
        for (d = 0; d < 4; ++d) {
            nx = (unsigned char)(x + retro_route_dx[d]);
            ny = (unsigned char)(y + retro_route_dy[d]);
            if (nx >= map->width || ny >= map->height) continue; /* -1 wraps to 255 */
            next = (unsigned short)((unsigned int)ny * map->width + nx);
            if (map->cells[next] == map->wall || (route->field[next >> 3] & (1 << (next & 7)))) continue;
            if ((route->tail + 1 == route->size ? 0 : route->tail + 1) == route->head) continue; /* queue full */
            retro_route_mark(route, cells, next, (unsigned char)((d + 2) & 3)); /* the way back */
        }
    }
    return route->head == route->tail;
}

static unsigned char retro_route_next(const RetroRoute *route, const RetroRouteMap *map, unsigned char x, unsigned char y)
{
    unsigned short cells = (unsigned short)((unsigned int)map->width * map->height), cell;
    if (x >= map->width || y >= map->height) return RETRO_ROUTE_UNKNOWN;
    cell = (unsigned short)((unsigned int)y * map->width + x);
    if (!(route->field[cell >> 3] & (1 << (cell & 7)))) return RETRO_ROUTE_UNKNOWN;
    if (x == route->x && y == route->y) return RETRO_ROUTE_HERE;
    return (unsigned char)((route->field[((cells + 7) >> 3) + (cell >> 2)] >> ((cell & 3) << 1)) & 3);
}

#endif
