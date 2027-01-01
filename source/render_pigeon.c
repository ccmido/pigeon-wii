/*
 * render_pigeon.c - the pigeon, built from simple shapes (F-19).
 * In its own space x is right, y is up and it looks along -z.
 */
#include "render.h"
#include "render_gx.h"
#include "tuning.h"

#include <math.h>

void wing_pose_update(wing_pose_t *w, float right, float left,
                      const pigeon_t *p)
{
    const float fold = p->mode == PIGEON_DIVE ? WING_FOLD_DIVE : 0.0f;
    const float fan = p->mode == PIGEON_GLIDE ? 1.0f : 0.0f;

    /* closed while it stands calmly, open at the first stroke */
    const bool calm = p->mode == PIGEON_GROUND && !p->pushing_right &&
                      !p->pushing_left && p->waiting == 0.0f;
    w->calm_frames = !calm ? 0 : w->calm_frames < WING_TUCK_AFTER
                   ? w->calm_frames + 1 : w->calm_frames;
    const float tuck = w->calm_frames >= WING_TUCK_AFTER ? 1.0f : 0.0f;
    w->tuck += (tuck - w->tuck) * (calm ? WING_FOLD_FOLLOW : WING_TIP_FOLLOW);

    w->right = right;
    w->left = left;
    w->right_tip += (right - w->right_tip) * WING_TIP_FOLLOW;
    w->left_tip += (left - w->left_tip) * WING_TIP_FOLLOW;
    w->fold += (fold - w->fold) * WING_FOLD_FOLLOW;
    w->fan += (fan - w->fan) * WING_FOLD_FOLLOW;
}

/* Places a part of the pigeon: size first, then a turn about x, then where. */
static void place(Mtx body, float x, float y, float z, float angle_x,
                  float sx, float sy, float sz)
{
    Mtx part, step;

    guMtxScale(part, sx, sy, sz);
    guMtxRotDeg(step, 'x', angle_x);
    guMtxConcat(step, part, part);
    guMtxTransApply(part, part, x, y, z);
    guMtxConcat(body, part, part);
    render_load_model(part);
}

static void ball(Mtx body, float x, float y, float z, float angle_x,
                 float sx, float sy, float sz, int detail, u32 col)
{
    place(body, x, y, z, angle_x, sx, sy, sz);
    GRRLIB_DrawSphere(1.0f, detail, detail, true, col);
}

static void corner(guVector v, guVector n, u32 col)
{
    GX_Position3f32(v.x, v.y, v.z);
    GX_Normal3f32(n.x, n.y, n.z);
    GX_Color1u32(col);
}

static guVector along(guVector a, guVector b, float k)
{
    const guVector v = { a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k,
                         a.z + (b.z - a.z) * k };
    return v;
}

/* A flat piece of feathers between two edges: a is the edge near the body and
 * b the far one, each from front to back, with a dark bar across. */
static void feathers(guVector a_front, guVector a_back, guVector b_front,
                     guVector b_back, u32 col)
{
    static const float AT[] = { 0.0f, WING_BAR_START, WING_BAR_END, 1.0f };
    guVector u, v, n;

    guVecSub(&b_front, &a_front, &u);
    guVecSub(&a_back, &a_front, &v);
    guVecCross(&v, &u, &n);
    guVecNormalize(&n);
    if (n.y < 0.0f) guVecScale(&n, &n, -1.0f);

    GX_Begin(GX_QUADS, GX_VTXFMT0, 3 * 4);
    for (int i = 0; i < 3; i++) {
        const u32 c = i == 1 ? COL_FEATHER_BAR : col;
        corner(along(a_front, a_back, AT[i]), n, c);
        corner(along(b_front, b_back, AT[i]), n, c);
        corner(along(b_front, b_back, AT[i + 1]), n, c);
        corner(along(a_front, a_back, AT[i + 1]), n, c);
    }
    GX_End();
}

/* A point out along the wing; angle lifts it and sweep turns it backwards. */
static guVector reach(guVector from, float side, float length, float angle,
                      float sweep)
{
    const float a = angle / DEGREES_PER_RADIAN, s = sweep / DEGREES_PER_RADIAN;
    const guVector v = { from.x + side * length * cosf(a) * cosf(s),
                         from.y + length * sinf(a),
                         from.z + length * cosf(a) * sinf(s) };
    return v;
}

static guVector behind(guVector from, float chord)
{
    from.z += chord;
    return from;
}

/* side is +1 for the right wing. A raised hand (negative pose) lifts it. */
static void draw_wing(float side, float pose, float tip_pose, float fold,
                      float tuck)
{
    const float open = 1.0f - tuck;
    const guVector root = { side * WING_ROOT_X, WING_ROOT_Y, WING_ROOT_Z };
    const guVector elbow = reach(root, side, WING_INNER * open, -pose * open, fold);
    const guVector tip = reach(elbow, side, WING_OUTER * open,
                               -tip_pose * open,
                               fold + WING_TIP_SWEEP);

    feathers(root, behind(root, WING_CHORD), elbow,
             behind(elbow, WING_CHORD_ELBOW), COL_WING);
    feathers(elbow, behind(elbow, WING_CHORD_ELBOW), tip,
             behind(tip, WING_CHORD_TIP), COL_WING_TIP);
}

/* A closed wing lies along the side of the body. */
static void draw_closed_wing(Mtx body, float side)
{
    ball(body, side * 0.22f, 0.05f, 0.08f, 6.0f, 0.08f, 0.17f, 0.44f, 10,
         COL_WING);
    ball(body, side * 0.235f, 0.03f, 0.22f, 6.0f, 0.075f, 0.15f, 0.06f, 8,
         COL_FEATHER_BAR);
    ball(body, side * 0.15f, 0.06f, 0.46f, 4.0f, 0.06f, 0.06f, 0.24f, 8,
         COL_WING_TIP);
}

static void draw_tail(float fan)
{
    const float half = TAIL_HALF + TAIL_FAN * fan;
    const guVector left = { -TAIL_ROOT_HALF, 0.05f, TAIL_START };
    const guVector right = { TAIL_ROOT_HALF, 0.05f, TAIL_START };
    const guVector left_end = { -half, 0.0f, TAIL_START + TAIL_LENGTH };
    const guVector right_end = { half, 0.0f, TAIL_START + TAIL_LENGTH };

    feathers(left, left_end, right, right_end, COL_WING);
}

/* A dark round spot straight below, to judge the height by. */
static void draw_shadow(const pigeon_t *p)
{
    Mtx at;

    guMtxTrans(at, p->x, p->floor + SHADOW_LIFT, p->z);
    render_load_model(at);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, SHADOW_SIDES);
    for (int i = 0; i < SHADOW_SIDES; i++) {
        const float a = i * 360.0f / SHADOW_SIDES / DEGREES_PER_RADIAN;
        GX_Position3f32(cosf(a) * SHADOW_RADIUS, 0.0f, sinf(a) * SHADOW_RADIUS);
        GX_Color1u32(COL_SHADOW);
    }
    GX_End();
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

/* Each leg swings about the hip; the distance walked moves it, so the feet do
 * not slide over the ground. */
static void draw_legs(Mtx upright, const pigeon_t *p, const actions_t *a)
{
    const float phase = a->steps / STEP_LENGTH * 180.0f / DEGREES_PER_RADIAN;

    for (int side = -1; side <= 1; side += 2) {
        const float swing = p->mode == PIGEON_GROUND
                          ? side * sinf(phase) * LEG_SWING * a->stride
                          : p->mode == PIGEON_LAND ? -LEG_SWING * 0.5f
                                                   : LEG_BACK;
        Mtx hip, step;

        guMtxRotDeg(hip, 'x', -swing);
        guMtxTransApply(hip, hip, side * LEG_X, -LEG_TOP, 0.0f);
        guMtxConcat(upright, hip, step);
        place(step, 0.0f, -LEG_LENGTH * 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
        GRRLIB_DrawCylinder(LEG_RADIUS, LEG_LENGTH, LEG_SIDES, true, COL_BEAK);
        place(step, 0.0f, -LEG_LENGTH, -FOOT_LENGTH * 0.25f, 0.0f,
              FOOT_WIDTH, LEG_RADIUS, FOOT_LENGTH);
        GRRLIB_DrawCube(1.0f, true, COL_BEAK);
    }
}

/* The neck bends down from its root when pecking, and moves back and forth
 * with the steps. */
static void draw_head(Mtx body, const actions_t *a)
{
    const float phase = a->steps / STEP_LENGTH * 360.0f / DEGREES_PER_RADIAN;
    const float root_y = 0.08f, root_z = -0.35f;
    Mtx bend, neck;

    guMtxRotDeg(bend, 'x', -PECK_NECK * a->peck);
    guMtxTransApply(bend, bend, 0.0f, root_y,
                    root_z - sinf(phase) * HEAD_BOB * a->stride);
    guMtxConcat(body, bend, neck);

    ball(neck, 0.0f, 0.11f, -0.08f, -35.0f, 0.16f, 0.25f, 0.17f, 10, COL_NECK);
    ball(neck, 0.0f, 0.32f, -0.21f, 0.0f, 0.14f, 0.14f, 0.16f, 10, COL_HEAD);
    for (int side = -1; side <= 1; side += 2)
        ball(neck, side * 0.12f, 0.35f, -0.27f, 0.0f, 0.035f, 0.035f, 0.035f,
             6, COL_EYE);
    place(neck, 0.0f, 0.30f, -0.42f, 85.0f, 1.0f, 1.0f, 1.0f);
    GRRLIB_DrawCone(BEAK_RADIUS, BEAK_LENGTH, LEG_SIDES, true, COL_BEAK);
}

void render_pigeon(const pigeon_t *p, const actions_t *a, const wing_pose_t *w)
{
    const guVector sun = { p->x + SUN_X, p->y + SUN_Y, p->z + SUN_Z };
    Mtx upright, body, step;

    render_begin_3d(false);
    draw_shadow(p);

    render_begin_3d(true);
    GRRLIB_SetLightAmbient(COL_AMBIENT);
    GRRLIB_SetLightDiff(0, sun, SUN_REACH, 1.0f, COL_SUN);

    /* left wing down is a positive bank, nose up a positive pitch */
    guMtxRotDeg(upright, 'z', p->bank);
    guMtxRotDeg(step, 'x', p->pitch);
    guMtxConcat(step, upright, upright);
    guMtxRotDeg(step, 'y', p->heading);
    guMtxConcat(step, upright, upright);
    guMtxTransApply(upright, upright, p->x, p->y + BODY_HEIGHT, p->z);
    guMtxRotDeg(step, 'x', -PECK_BODY * a->peck);
    guMtxConcat(upright, step, body);

    ball(body, 0.0f, 0.0f, 0.0f, 8.0f, 0.27f, 0.26f, 0.52f, 12, COL_BODY);
    draw_head(body, a);
    if (w->tuck > WING_TUCKED) {
        draw_closed_wing(body, 1.0f);
        draw_closed_wing(body, -1.0f);
    }
    if (p->mode == PIGEON_GROUND || p->mode == PIGEON_LAND || a->in_feet >= 0)
        draw_legs(upright, p, a);

    render_load_model(body);
    draw_tail(w->fan);
    if (w->tuck <= WING_TUCKED) {
        draw_wing(1.0f, w->right, w->right_tip, w->fold, w->tuck);
        draw_wing(-1.0f, w->left, w->left_tip, w->fold, w->tuck);
    }
    GRRLIB_SetLightOff();
}
