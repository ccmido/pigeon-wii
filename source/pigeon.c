#include "pigeon.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <string.h>

#define DT (1.0f / FRAMES_PER_SECOND)

void pigeon_init(pigeon_t *p)
{
    memset(p, 0, sizeof *p);
    p->mode = PIGEON_GROUND;
    p->stroke_right = p->stroke_left = TAKEOFF_PAIR_FRAMES + 1;
}

/* Moves v towards target; rate is the part of the gap closed per second. */
static void approach(float *v, float target, float rate)
{
    *v += (target - *v) * rate * DT;
}

/* Lift and thrust grow with the stroke itself, without waiting for its end
 * or for the other wing. F-6. */
static void lift(pigeon_t *p, float strength)
{
    if (strength <= 0.0f) return;
    p->climb += LIFT_PER_FLAP * strength * world_lift_factor(p->y);
    if (p->speed < FLIGHT_SPEED_MAX) {
        p->speed += THRUST_PER_FLAP * strength;
        if (p->speed > FLIGHT_SPEED_MAX) p->speed = FLIGHT_SPEED_MAX;
    }
    p->since_flap = 0;
    p->mode = PIGEON_FLAP;
}

static void follow_stroke(int *since, int *pushing, float strength)
{
    if (strength > 0.0f && !*pushing) *since = 0;
    else if (*since <= TAKEOFF_PAIR_FRAMES) ++*since;
    *pushing = strength > 0.0f;
}

/* In the air every push lifts. On the ground both wings must begin together
 * (F-16), so a hand that pecks or walks never takes off by accident. */
static void push(pigeon_t *p, float right, float left)
{
    follow_stroke(&p->stroke_right, &p->pushing_right, right);
    follow_stroke(&p->stroke_left, &p->pushing_left, left);

    if (p->mode == PIGEON_LAND) {
        /* the end of a stroke older than the landing does not cancel it */
        p->landing++;
        if (!(right > 0.0f && p->stroke_right < p->landing) &&
            !(left > 0.0f && p->stroke_left < p->landing))
            return;
    }
    if (p->mode == PIGEON_GROUND) {
        const bool right_new = p->stroke_right <= TAKEOFF_PAIR_FRAMES;
        const bool left_new = p->stroke_left <= TAKEOFF_PAIR_FRAMES;
        if (right_new || left_new) p->waiting += right + left;
        else                       p->waiting = 0.0f;
        if (!right_new || !left_new) return;
        lift(p, p->waiting);
        p->waiting = 0.0f;
        return;
    }
    lift(p, right + left);
}

/* side is +1 for the right wing and -1 for the left. The turn waits for the
 * other wing, because two hands never flap in the same frame and the pigeon
 * would wobble. F-7. */
static void flap(pigeon_t *p, float side, float strength)
{
    if (strength <= 0.0f || p->mode == PIGEON_GROUND) return;
    if (strength > FLAP_STRENGTH_MAX) strength = FLAP_STRENGTH_MAX;

    const float signed_strength = side * strength;
    if (p->pair_frames > 0 && p->pair_strength * side < 0.0f) {
        const float diff = signed_strength + p->pair_strength;
        if (fabsf(diff) > PAIR_DEAD_ZONE)
            p->turn_left += TURN_PER_FLAP
                            * (diff - copysignf(PAIR_DEAD_ZONE, diff));
        p->pair_frames = 0;
    } else {
        p->pair_strength = signed_strength;
        p->pair_frames = PAIR_FRAMES + 1;
    }
}

static void update_mode(pigeon_t *p, const wings_t *w)
{
    const float pitch_down = (w->tilt_right + w->tilt_left) * 0.5f;

    if (p->mode == PIGEON_GROUND || p->mode == PIGEON_LAND) return;
    if (p->since_flap < GLIDE_AFTER_FRAMES)
        p->mode = PIGEON_FLAP;
    else if (pitch_down > (p->mode == PIGEON_DIVE ? DIVE_EXIT_TILT
                                                  : DIVE_ENTER_TILT))
        p->mode = PIGEON_DIVE;
    else
        p->mode = PIGEON_GLIDE;
}

/* Returns how fast the pigeon turns, in degrees per second. */
static float turn_rate(pigeon_t *p, const wings_t *w)
{
    float home, rate;

    if (world_near_edge(p->x, p->z, &home)) {
        const float away = wrap_degrees(home - p->heading);
        if (fabsf(away) > EDGE_HOME_ANGLE) {
            p->turn_left = 0.0f;
            return copysignf(EDGE_TURN_RATE, away);
        }
    }

    rate = p->turn_left * TURN_EASE;
    p->turn_left -= rate * DT;
    if (p->mode == PIGEON_GLIDE) {
        /* half the difference between the hands; left hand lower = left */
        const float lean = (w->tilt_left - w->tilt_right) * 0.5f;
        if (fabsf(lean) > BANK_DEAD_ZONE) {
            float bank_rate = (fabsf(lean) - BANK_DEAD_ZONE) * BANK_TURN_RATE;
            if (bank_rate > BANK_TURN_MAX) bank_rate = BANK_TURN_MAX;
            rate += copysignf(bank_rate, lean);
        }
    }
    return rate;
}

/* Forward at a walk, or sliding to a stop after a landing. */
static void walk(pigeon_t *p, const orders_t *o)
{
    const float wish = o->walk * WALK_SPEED * (o->walk < 0.0f ? WALK_BACK : 1.0f);

    p->turn_left = 0.0f;
    p->pair_frames = 0;
    approach(&p->speed, wish, fabsf(p->speed) > WALK_SPEED ? GROUND_FRICTION
                                                          : WALK_RATE);
}

static void move(pigeon_t *p)
{
    const float h = p->heading / DEGREES_PER_RADIAN;
    const float from_x = p->x, from_z = p->z;

    p->x = world_clamp(p->x - sinf(h) * p->speed * DT);
    p->z = world_clamp(p->z - cosf(h) * p->speed * DT);
    if (world_push_out(&p->x, &p->z, p->y, PIGEON_RADIUS)) {
        /* slides along the wall and loses speed when it hits it head on */
        const float real = -((p->x - from_x) * sinf(h)
                             + (p->z - from_z) * cosf(h)) / DT;
        p->speed += (real - p->speed) * WALL_SLOWS;
        if (p->mode != PIGEON_GROUND && p->speed < 0.0f) p->speed = 0.0f;
    }

    p->floor = world_surface(p->x, p->z, p->y);
    if (p->mode == PIGEON_GROUND && p->y > p->floor + LEDGE) {
        p->mode = PIGEON_GLIDE;          /* walked over the edge */
        p->since_flap = GLIDE_AFTER_FRAMES;
        if (p->speed < 0.0f) p->speed = 0.0f;
    }

    p->y += p->climb * DT;
    if (p->y >= WORLD_CEILING) {
        p->y = WORLD_CEILING;
        if (p->climb > 0.0f) p->climb = 0.0f;
    }
    if (p->y <= p->floor && p->climb <= 0.0f) {
        p->y = p->floor;
        p->climb = 0.0f;
        p->mode = PIGEON_GROUND;
    }
}

void pigeon_update(pigeon_t *p, const wings_t *w, const orders_t *o)
{
    p->since_flap++;
    if (p->pair_frames > 0 && --p->pair_frames == 0)
        p->turn_left += TURN_PER_FLAP * p->pair_strength;    /* one wing only */
    push(p, w->push_right, w->push_left);
    flap(p, 1.0f, w->flap_right);
    flap(p, -1.0f, w->flap_left);
    update_mode(p, w);

    const float above = p->y - p->floor;
    if (o->land && p->mode != PIGEON_GROUND && p->mode != PIGEON_LAND &&
        above < LAND_HEIGHT) {
        p->mode = PIGEON_LAND;
        p->landing = 0;
    } else if (p->mode == PIGEON_LAND && above > LAND_HEIGHT * 1.5f) {
        p->mode = PIGEON_GLIDE;          /* slid past the edge of a box */
        p->since_flap = GLIDE_AFTER_FRAMES;
    }

    if (p->mode == PIGEON_GROUND) {
        walk(p, o);
    } else if (p->mode == PIGEON_LAND) {
        approach(&p->climb, -fminf(LAND_SINK_MAX, LAND_SINK_MIN
                                                  + LAND_SINK_PER_METRE * above),
                 LAND_RATE);
        approach(&p->speed, 0.0f, LAND_BRAKE);
    } else if (p->mode == PIGEON_DIVE) {
        approach(&p->climb, -DIVE_SINK, DIVE_RATE);
        approach(&p->speed, DIVE_SPEED, DIVE_SPEED_RATE);
    } else {
        approach(&p->climb, -GLIDE_SINK, CLIMB_DECAY);
        approach(&p->speed, GLIDE_SPEED, SPEED_DECAY);
    }

    const float rate = p->mode == PIGEON_GROUND ? -o->turn * WALK_TURN
                                                : turn_rate(p, w);
    p->heading = wrap_degrees(p->heading + rate * DT);
    move(p);

    const bool level = p->mode == PIGEON_GROUND || p->mode == PIGEON_LAND;
    approach(&p->pitch, level ? 0.0f : atan2f(p->climb, p->speed + 1.0f)
                                       * DEGREES_PER_RADIAN, POSE_RATE);
    approach(&p->bank, level ? 0.0f : rate * BANK_PER_TURN_RATE, POSE_RATE);
}
