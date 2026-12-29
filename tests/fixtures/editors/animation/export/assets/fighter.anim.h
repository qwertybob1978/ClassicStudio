/* Animation tables for 'fighter' (dos-x86), generated - do not edit. */
/* Durations are ticks of the rate below; sprite frame numbers index the sprite dataset frames. */
#define FIGHTER_TICK_HZ 60
#define FIGHTER_STATE_COUNT 6
#define FIGHTER_INITIAL_STATE 0

enum {
    FIGHTER_STATE_IDLE = 0,
    FIGHTER_STATE_WALK = 1,
    FIGHTER_STATE_JUMP = 2,
    FIGHTER_STATE_ATTACK1 = 3,
    FIGHTER_STATE_HURT = 4,
    FIGHTER_STATE_BLOCK = 5,
    FIGHTER_STATE_END_MARKER = 6
};

/* Trigger kinds: 0 = end of state, 1 = input, 2 = condition. Ids index the enums below. */
enum {
    FIGHTER_TRIG_END = 0, FIGHTER_TRIG_INPUT = 1, FIGHTER_TRIG_COND = 2,
    FIGHTER_INPUT_LEFT = 0,
    FIGHTER_INPUT_RIGHT = 1,
    FIGHTER_INPUT_UP = 2,
    FIGHTER_INPUT_PUNCH = 3,
    FIGHTER_INPUT_GUARD = 4,
    FIGHTER_COND_HIT = 0,
    FIGHTER_COND_STOPPED = 1,
    FIGHTER_COND_RELEASED = 2,
    FIGHTER_TRIG_END_MARKER = 0
};

/* kind: 0 hurt, 1 attack, 2 push, 3 ground */
typedef struct { short x, y, w, h; unsigned char kind; } FIGHTER_Box;
typedef struct { short damage; short knock_x, knock_y; unsigned short hit_stun; } FIGHTER_Attack;
typedef struct { unsigned short sprite_frame; unsigned short duration; short off_x, off_y; unsigned short first_box; unsigned char box_count; unsigned char attack; } FIGHTER_Frame;
typedef struct { unsigned char kind, id, target; unsigned short win_start, win_end; } FIGHTER_Transition;
typedef struct { unsigned short first_frame; unsigned char frame_count, loop; unsigned short first_transition; unsigned char transition_count; } FIGHTER_State;

#define FIGHTER_BOX_COUNT 39
#define FIGHTER_FRAME_COUNT 14

static const FIGHTER_Box fighter_boxes[39] = {
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 24, 14, 8, 8, 1 },
    { 8, 4, 16, 42, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 8, 6, 16, 40, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 },
    { 6, 6, 20, 40, 0 },
    { 10, 12, 12, 36, 2 },
    { 8, 46, 16, 2, 3 }
};

static const FIGHTER_Attack fighter_attacks[1] = {
    { 8, 3, 0, 14 }
};

static const FIGHTER_Frame fighter_frames[14] = {
    { 0, 8, 0, 0, 0, 3, 255 },
    { 1, 8, 0, 0, 3, 3, 255 },
    { 2, 5, 1, 0, 6, 3, 255 },
    { 3, 5, 1, 0, 9, 3, 255 },
    { 4, 5, 1, 0, 12, 3, 255 },
    { 5, 5, 1, 0, 15, 3, 255 },
    { 6, 6, 0, -6, 18, 2, 255 },
    { 7, 12, 0, -14, 20, 2, 255 },
    { 6, 6, 0, -6, 22, 2, 255 },
    { 8, 4, 0, 0, 24, 3, 255 },
    { 9, 4, 0, 0, 27, 3, 0 },
    { 10, 8, 0, 0, 30, 3, 255 },
    { 11, 14, -2, 0, 33, 3, 255 },
    { 12, 6, 0, 0, 36, 3, 255 }
};

static const FIGHTER_Transition fighter_transitions[17] = {
    { 1, 0, 1, 0, 65535 },
    { 1, 1, 1, 0, 65535 },
    { 1, 2, 2, 0, 65535 },
    { 1, 3, 3, 0, 65535 },
    { 1, 4, 5, 0, 65535 },
    { 2, 0, 4, 0, 65535 },
    { 2, 1, 0, 0, 65535 },
    { 1, 2, 2, 0, 65535 },
    { 1, 3, 3, 0, 65535 },
    { 2, 0, 4, 0, 65535 },
    { 0, 0, 0, 0, 65535 },
    { 2, 0, 4, 0, 65535 },
    { 0, 0, 0, 0, 65535 },
    { 1, 3, 3, 8, 16 },
    { 2, 0, 4, 0, 65535 },
    { 0, 0, 0, 0, 65535 },
    { 2, 2, 0, 0, 65535 }
};

static const FIGHTER_State fighter_states[6] = {
    { 0, 2, 1, 0, 6 } /* idle */,
    { 2, 4, 1, 6, 4 } /* walk */,
    { 6, 3, 0, 10, 2 } /* jump */,
    { 9, 3, 0, 12, 3 } /* attack1 */,
    { 12, 1, 0, 15, 1 } /* hurt */,
    { 13, 1, 1, 16, 1 } /* block */
};
#define FIGHTER_MOVE_MAX_INPUTS 3
#define FIGHTER_MOVE_COUNT 3
typedef struct { unsigned char length; unsigned char inputs[FIGHTER_MOVE_MAX_INPUTS]; unsigned char state; } FIGHTER_Move;

static const FIGHTER_Move fighter_moves[3] = {
    { 1, { 3, 0, 0 }, 3 } /* Punch */,
    { 1, { 2, 0, 0 }, 2 } /* Jump */,
    { 3, { 1, 1, 3 }, 3 } /* Dash punch */
};
