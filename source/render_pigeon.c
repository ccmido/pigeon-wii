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
static void draw_wing(float side, float pose, float tip_pose, float fold)
{
    const guVector root = { side * WING_ROOT_X, WING_ROOT_Y, WING_ROOT_Z };
    const guVector elbow = reach(root, side, WING_INNER, -pose, fold);
    const guVector tip = reach(elbow, side, WING_OUTER, -tip_pose,
                               fold + WING_TIP_SWEEP);

    feathers(root, behind(root, WING_CHORD), elbow,
             behind(elbow, WING_CHORD_ELBOW), COL_WING);
    feathers(elbow, behind(elbow, WING_CHORD_ELBOW), tip,
             behind(tip, WING_CHORD_TIP), COL_WING_TIP);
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

    guMtxTrans(at, p->x, 0.0f, p->z);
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

static void draw_legs(Mtx body)
{
    for (int side = -1; side <= 1; side += 2) {
        place(body, side * LEG_X, -LEG_TOP - LEG_LENGTH * 0.5f, 0.0f, 0.0f,
              1.0f, 1.0f, 1.0f);
        GRRLIB_DrawCylinder(LEG_RADIUS, LEG_LENGTH, LEG_SIDES, true, COL_BEAK);
        place(body, side * LEG_X, -LEG_TOP - LEG_LENGTH, -FOOT_LENGTH * 0.25f,
              0.0f, FOOT_WIDTH, LEG_RADIUS, FOOT_LENGTH);
        GRRLIB_DrawCube(1.0f, true, COL_BEAK);
    }
}

void render_pigeon(const pigeon_t *p, const wing_pose_t *w)
{
    const guVector sun = { p->x + SUN_X, p->y + SUN_Y, p->z + SUN_Z };
    Mtx body, step;

    render_begin_3d(false);
    draw_shadow(p);

    render_begin_3d(true);
    GRRLIB_SetLightAmbient(COL_AMBIENT);
    GRRLIB_SetLightDiff(0, sun, SUN_REACH, 1.0f, COL_SUN);

    /* left wing down is a positive bank, nose up a positive pitch */
    guMtxRotDeg(body, 'z', p->bank);
    guMtxRotDeg(step, 'x', p->pitch);
    guMtxConcat(step, body, body);
    guMtxRotDeg(step, 'y', p->heading);
    guMtxConcat(step, body, body);
    guMtxTransApply(body, body, p->x, p->y + BODY_HEIGHT, p->z);

    ball(body, 0.0f, 0.0f, 0.0f, 8.0f, 0.27f, 0.26f, 0.52f, 12, COL_BODY);
    ball(body, 0.0f, 0.19f, -0.43f, -35.0f, 0.16f, 0.25f, 0.17f, 10, COL_NECK);
    ball(body, 0.0f, 0.40f, -0.56f, 0.0f, 0.14f, 0.14f, 0.16f, 10, COL_HEAD);
    for (int side = -1; side <= 1; side += 2)
        ball(body, side * 0.12f, 0.43f, -0.62f, 0.0f, 0.035f, 0.035f, 0.035f,
             6, COL_EYE);
    place(body, 0.0f, 0.38f, -0.77f, 85.0f, 1.0f, 1.0f, 1.0f);
    GRRLIB_DrawCone(BEAK_RADIUS, BEAK_LENGTH, LEG_SIDES, true, COL_BEAK);

    render_load_model(body);
    draw_tail(w->fan);
    draw_wing(1.0f, w->right, w->right_tip, w->fold);
    draw_wing(-1.0f, w->left, w->left_tip, w->fold);
    if (p->mode == PIGEON_GROUND) draw_legs(body);
    GRRLIB_SetLightOff();
}
