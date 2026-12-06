/* bia2_input.c -- physical controls mapped onto the engine's touch screen.
 *
 * The 1.0.4 build has no keyboard path for gameplay: its HUD is a set of
 * on-screen controls and it reads BIA2.nativeTouchPressed/Moved/Released in
 * 800x480 design coordinates. The port therefore injects synthetic touches at
 * the same points the Vita port measured:
 *
 *   left stick  -> the HUD's move stick   (121, 354), radius 50
 *   right stick -> look drags from       (520, 240)
 *   ZR          -> Fire                  (660, 356), hold
 *   ZL          -> iron sight            (782, 469), tap
 *   A           -> context action        (398,  49), tap
 *   B           -> run / dash            (762, 272), hold
 *   X           -> stance                ( 17, 456), tap
 *   Y           -> weapon / reload       (689,  35), tap
 *   +           -> pause                 ( 43,  39), tap
 *
 * The real touch panel is passed through, scaled from the window to design
 * space. MIT.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <switch.h>

#include "bia2.h"
#include "rt_pad.h"
#include "rt_settings.h"
#include "so_util.h"
#include "util.h"

#define DESIGN_W 800
#define DESIGN_H 480

#define MOVE_X 121
#define MOVE_Y 354
#define STICK_RADIUS 50
#define STICK_ENGAGE 0.25f
#define STICK_RELEASE 0.12f

#define LOOK_X 520
#define LOOK_Y 240
#define LOOK_SPEED_X 24.0f
#define LOOK_SPEED_Y 14.0f
#define LOOK_DZ 0.15f
#define LOOK_BOX_X 180
#define LOOK_BOX_Y 150
#define LOOK_SLOT 4
#define LOOK_SLOT_ALT 8
#define CAM_LEVEL 4.0f / 10.0f

#define FIRE_X 650
#define FIRE_Y 407
#define AIM_X 782
#define AIM_Y 469
#define INTERACT_X 398
#define INTERACT_Y 300
#define COVER_X 742
#define COVER_Y 296
#define STANCE_X 17
#define STANCE_Y 456
#define WEAPON_X 665
#define WEAPON_Y 47
#define SWIPE_LEFT_X 560
#define SWIPE_RIGHT_X 770
#define PAUSE_X 43
#define PAUSE_Y 39
#define GRENADE_X 744
#define GRENADE_Y 92

typedef void (*fn_touch)(void *env, void *thiz, int x, int y, int id);
typedef void (*fn_key)(void *env, void *thiz, int keycode);

static fn_touch f_pressed, f_moved, f_released;
static fn_key f_key_down, f_key_up;

typedef struct {
  int down;
  int x, y;
} Slot;

static Slot s_slots[16];
static int s_stick_down;
static int s_look_id = LOOK_SLOT;
static float s_look_fx, s_look_fy;
static int s_pending_release[16];

static void emit(fn_touch fn, int x, int y, int id) {
  if (fn)
    fn(g_jni_env, g_bia2_cls_bia2, x, y, id);
}

static void slot_set(int id, int x, int y) {
  Slot *s = &s_slots[id];
  if (!s->down) {
    s->down = 1;
    s->x = x;
    s->y = y;
    static int logged;
    if (logged++ < 12)
      debugPrintf("[input] touch %d pressed at %d,%d\n", id, x, y);
    emit(f_pressed, x, y, id);
  } else if (s->x != x || s->y != y) {
    s->x = x;
    s->y = y;
    emit(f_moved, x, y, id);
  }
}

static void slot_release(int id) {
  Slot *s = &s_slots[id];
  if (s->down) {
    s->down = 0;
    emit(f_released, s->x, s->y, id);
  }
}

static void slot_tap(int id, int x, int y) {
  slot_set(id, x, y);
  s_pending_release[id] = 10; /* ~166 ms: the engine filters short taps */
}

/* Weapon-bar swipes: the engine only sees a press, a few moves, then a
 * release. A direct tap does not switch; the horizontal travel does. */
static int s_swipe_on[16], s_swipe_step[16];
static int s_swipe_x0[16], s_swipe_x1[16], s_swipe_y[16];

static void swipe_start(int slot, int x0, int y0, int x1, int y1) {
  if (s_swipe_on[slot])
    return;
  s_swipe_on[slot] = 1;
  s_swipe_step[slot] = 0;
  s_swipe_x0[slot] = x0;
  s_swipe_x1[slot] = x1;
  s_swipe_y[slot] = y0;
  (void)y1;
  slot_set(slot, x0, y0);
}

static void swipe_poll(void) {
  for (int slot = 0; slot < 16; slot++) {
    if (!s_swipe_on[slot])
      continue;
    s_swipe_step[slot]++;
    if (s_swipe_step[slot] >= 4) {
      slot_set(slot, s_swipe_x1[slot], s_swipe_y[slot]);
      slot_release(slot);
      s_swipe_on[slot] = 0;
    } else {
      const int x = s_swipe_x0[slot] +
                    (s_swipe_x1[slot] - s_swipe_x0[slot]) * s_swipe_step[slot] / 4;
      slot_set(slot, x, s_swipe_y[slot]);
    }
  }
}

/* The engine's GUILevel array: level 0x10 is the in-game HUD. When it is not
 * present (cutscene, camera-only tutorial step), the left stick must not send
 * synthetic touches. Unknown means enabled, so a missing symbol cannot lock
 * the player out. */
static int hud_visible(void) {
  typedef void *(*fn_get_game)(void);
  typedef int (*fn_get_param)(void *, int, int);
  static fn_get_game get_game;
  static fn_get_param get_param;
  static int logged = -1;
  if (!get_game) {
    get_game = (fn_get_game)so_try_find_addr_rx(&g_bia2_mod, "_Z7GetGamev");
    get_param = (fn_get_param)so_try_find_addr_rx(&g_bia2_mod, "_ZN8GUILevel13GetParamValueEii");
  }
  if (!get_game || !get_param)
    return 1;
  uintptr_t game = (uintptr_t)get_game();
  if (!game)
    return 1;
  void **levels = *(void ***)(game + 0x1360);
  if (!levels)
    return 1;
  void *hud = levels[0x10];
  int on = hud && *(int *)((uintptr_t)hud + 8) > 9 && get_param(hud, 9, 5) > 0 &&
           get_param(hud, 9, 6) > 0;
  if (on != logged) {
    logged = on;
    debugPrintf("[input] HUD %s -> left stick %s\n", on ? "visible" : "hidden",
                on ? "on" : "off");
  }
  return on;
}
void bia2_input_init(void) {
  char sym[192];
#define R(name) (snprintf(sym, sizeof sym, "%s%s", BIA2_PFX, name), (void *)so_try_find_addr_rx(&g_bia2_mod, sym))
  f_pressed = (fn_touch)R("BIA2_nativeTouchPressed");
  f_moved = (fn_touch)R("BIA2_nativeTouchMoved");
  f_released = (fn_touch)R("BIA2_nativeTouchReleased");
  f_key_down = (fn_key)R("BIA2_nativeSetOnKeyDown");
  f_key_up = (fn_key)R("BIA2_nativeSetOnKeyUp");
#undef R
  if (!f_pressed || !f_moved || !f_released)
    debugPrintf("[input] WARNING: touch entry points missing\n");
  hidInitializeTouchScreen();
  rt_pad_setup(1, 1);
  debugPrintf("[input] ready: touch %d/%d/%d, keys %d/%d\n", f_pressed != NULL,
              f_moved != NULL, f_released != NULL, f_key_down != NULL, f_key_up != NULL);
}

static void physical_touch(void) {
  static HidTouchScreenState state;
  static int last_count = -1;
  static int phys_down[4];
  static int echo[4];
  static unsigned polls;
  memset(&state, 0, sizeof state);
  const size_t n = hidGetTouchScreenStates(&state, 1);
  if ((polls++ % 60) == 0)
    debugPrintf("[input] hid touch states=%u count=%d\n", (unsigned)n, (int)state.count);
  if (n == 0) {
    /* No new sample. Send the one-shot move after a press now, so a menu
     * button sees press, move, then release. */
    for (int i = 0; i < 4; i++)
      if (echo[i]) {
        echo[i] = 0;
        emit(f_moved, s_slots[i].x, s_slots[i].y, i);
      }
    return;
  }
  if (state.count != last_count) {
    last_count = state.count;
    if (state.count > 0)
      debugPrintf("[input] panel touches: %d (first %d,%d)\n", (int)state.count,
                  (int)state.touches[0].x, (int)state.touches[0].y);
  }
  int seen[4] = {0, 0, 0, 0};
  for (int i = 0; i < state.count && i < 4; i++) {
    const int id = i;
    const int x = (int)((long)state.touches[i].x * DESIGN_W / 1280);
    const int y = (int)((long)state.touches[i].y * DESIGN_H / 720);
    seen[id] = 1;
    const int is_new = !phys_down[id];
    if (is_new)
      echo[id] = 1;
    phys_down[id] = 1;
    slot_set(id, x, y);
    if (!is_new && echo[id]) {
      echo[id] = 0;
      emit(f_moved, x, y, id);
    }
  }
  for (int i = 0; i < 4; i++)
    if (!seen[i] && phys_down[i]) {
      phys_down[i] = 0;
      echo[i] = 0;
      slot_release(i);
    }
}

/* Vita BIA2's camera drag: a held touch moves with the right stick; when it
 * reaches the edge of a 180x150 box the owner id flips (4 <-> 8), the new id
 * presses at the anchor and the old one lifts. The engine computes a per-frame
 * delta from the owning touch, so this turns without limit and without the
 * release/re-press stutter of a per-frame swipe. */
static float look_curve(float v) {
  float a = fabsf(v);
  if (a <= LOOK_DZ)
    return 0.0f;
  float t = (a - LOOK_DZ) / (1.0f - LOOK_DZ);
  if (t > 1.0f)
    t = 1.0f;
  t = 0.35f * t + 0.65f * t * t;
  return v < 0.0f ? -t : t;
}

static void look_release(int id) {
  if (s_slots[id].down)
    slot_release(id);
}

static void look_press(int id) {
  s_look_fx = (float)LOOK_X;
  s_look_fy = (float)LOOK_Y;
  slot_set(id, LOOK_X, LOOK_Y);
}

static void look_poll(float dx, float dy) {
  static int lp;
  if (lp++ < 12)
    debugPrintf("[input] lookpoll id=%d down=%d fx=%.1f fy=%.1f dx=%.2f dy=%.2f\n", s_look_id,
                s_slots[s_look_id].down, s_look_fx, s_look_fy, dx, dy);
  const float vx = look_curve(dx) * LOOK_SPEED_X * CAM_LEVEL;
  const float vy = look_curve(dy) * LOOK_SPEED_Y * CAM_LEVEL;
  if (vx == 0.0f && vy == 0.0f) {
    look_release(LOOK_SLOT);
    look_release(LOOK_SLOT_ALT);
    return;
  }
  if (!s_slots[s_look_id].down) {
    look_press(s_look_id);
    return; /* the first frame after a press always yields delta 0 */
  }
  s_look_fx += vx;
  s_look_fy += vy;
  const int nx = (int)s_look_fx, ny = (int)s_look_fy;
  if (nx != s_slots[s_look_id].x || ny != s_slots[s_look_id].y)
    slot_set(s_look_id, nx, ny);
  if (nx < LOOK_X - LOOK_BOX_X || nx > LOOK_X + LOOK_BOX_X || ny < LOOK_Y - LOOK_BOX_Y ||
      ny > LOOK_Y + LOOK_BOX_Y) {
    static int wrap_logged;
    if (wrap_logged++ < 6)
      debugPrintf("[input] look wrap nx=%d ny=%d fx=%.1f fy=%.1f vx=%.2f vy=%.2f id=%d\n", nx, ny,
                  s_look_fx, s_look_fy, vx, vy, s_look_id);
    const int old = s_look_id;
    s_look_id = old == LOOK_SLOT ? LOOK_SLOT_ALT : LOOK_SLOT;
    look_press(s_look_id);
    look_release(old);
  }
}
void bia2_input_poll(void) {
  swipe_poll();
  for (int i = 0; i < 16; i++)
    if (s_pending_release[i]) {
      if (--s_pending_release[i] == 0)
        slot_release(i);
    }
  physical_touch();

  PadState pad;
  rt_pad_slot(&pad, RT_PAD_HANDHELD);
  padUpdate(&pad);
  float sticks[4] = {0, 0, 0, 0};
  const u64 buttons = rt_pad_read(&pad, sticks);

  /* Move: the left stick's vector becomes a touch on the HUD stick. The first
   * press must land on the control's centre: the engine tests "inside the
   * control" when the press is dispatched, so starting at the edge made the
   * stick ignore the whole drag. */
  const int hud = hud_visible();
  const float mx = sticks[0], my = sticks[1];
  const float mag = mx * mx + my * my;
  int stick_just_started = 0;
  if (!hud && s_stick_down) {
    s_stick_down = 0;
    slot_release(3);
  }
  if (hud && !s_stick_down && mag > STICK_ENGAGE * STICK_ENGAGE) {
    s_stick_down = 1;
    stick_just_started = 1;
    slot_set(3, MOVE_X, MOVE_Y);
  }
  if (hud && s_stick_down) {
    if (mag < STICK_RELEASE * STICK_RELEASE) {
      s_stick_down = 0;
      slot_release(3);
    } else if (!stick_just_started) {
      const float len = sqrtf(mag);
      const float nx = len > 0.0f ? mx / len : 0.0f;
      const float ny = len > 0.0f ? my / len : 0.0f;
      slot_set(3, MOVE_X + (int)(nx * STICK_RADIUS), MOVE_Y - (int)(ny * STICK_RADIUS));
    }
  }

  /* Look: a continuous drag. Each frame the touch is pressed at the anchor,
   * moved by the stick's delta, and the next frame it returns; the engine sees
   * a stream of short drags. */
  const float rx = sticks[2], ry = sticks[3];
  static int look_logged;
  static unsigned stick_polls;
  if ((stick_polls++ % 120) == 0)
    debugPrintf("[input] sticks L=%.2f,%.2f R=%.2f,%.2f style=0x%llx\n", mx, my, rx, ry,
                (unsigned long long)padGetStyleSet(&pad));
  look_poll(rx, -ry);
  if (rx * rx + ry * ry > LOOK_DZ * LOOK_DZ && look_logged++ < 4)
    debugPrintf("[input] look engaged R=%.2f,%.2f\n", rx, ry);

  /* Fire: a held touch. */
  if (buttons & HidNpadButton_ZR)
    slot_set(5, FIRE_X, FIRE_Y);
  else
    slot_release(5);

  /* Taps. They fire once per press, not every frame. */
  static u64 prev;
  const u64 pressed = buttons & ~prev;
  prev = buttons;
  if (pressed & HidNpadButton_ZL) slot_tap(7, AIM_X, AIM_Y);
  static int a_hold, a_frames;
  if (pressed & HidNpadButton_A) {
    /* Early screens (the "TAP THE SCREEN" splash) get ONE touch, low on the
     * screen where the prompt is drawn. Gameplay: the same HUD button is
     * cover when cover exists and sprint when it does not; a short tap must
     * release, a long hold must stay down for the engine to see sprint. */
    if (g_bia2_frame_no < 600) {
      slot_tap(0, 400, 400);
    } else {
      a_hold = 1;
      a_frames = 0;
      slot_set(2, COVER_X, COVER_Y);
    }
  }
  if (a_hold) {
    if (buttons & HidNpadButton_A) {
      if (a_frames < 12) {
        a_frames++;
        if (a_frames == 12)
          debugPrintf("[input] A held -> sprint\n");
      }
    } else {
      a_hold = 0;
      slot_release(2);
    }
  }
  if (pressed & HidNpadButton_B) slot_tap(6, INTERACT_X, INTERACT_Y);
  if (pressed & HidNpadButton_R) slot_tap(1, GRENADE_X, GRENADE_Y);
  if (pressed & HidNpadButton_X) slot_tap(0, STANCE_X, STANCE_Y);
  if (pressed & HidNpadButton_Y) slot_tap(1, WEAPON_X, WEAPON_Y);
  if (pressed & HidNpadButton_Plus) slot_tap(2, PAUSE_X, PAUSE_Y);

  /* D-pad up/down = digital movement; left/right = weapon-bar swipe. */
  static int dpad_down;
  if (hud && !s_stick_down) {
    int dy = 0;
    if (buttons & HidNpadButton_Up) dy = 1;
    if (buttons & HidNpadButton_Down) dy = -1;
    if (dy) {
      if (!dpad_down) {
        dpad_down = 1;
        slot_set(3, MOVE_X, MOVE_Y);
      } else {
        slot_set(3, MOVE_X, MOVE_Y - dy * STICK_RADIUS);
      }
    } else if (dpad_down) {
      dpad_down = 0;
      slot_release(3);
    }
  }
  if (pressed & HidNpadButton_Left)
    swipe_start(6, WEAPON_X, WEAPON_Y, SWIPE_LEFT_X, WEAPON_Y);
  if (pressed & HidNpadButton_Right)
    swipe_start(6, WEAPON_X, WEAPON_Y, SWIPE_RIGHT_X, WEAPON_Y);
}





























