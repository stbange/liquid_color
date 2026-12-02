#include "studio.h"
#include <math.h>
#include <string.h>

static bool inside(Box r, float x, float y) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}
static double instant(Uint64 timestamp) {
    return (double)(timestamp ? timestamp : SDL_GetTicksNS()) * 1e-9;
}
static double mm_x(const Studio *a, float x) {
    return (x - a->paper.x) * a->sheet.width_mm / a->paper.w;
}
static double mm_y(const Studio *a, float y) {
    return (y - a->paper.y) * a->sheet.width_mm / a->paper.w;
}
static double pressure(Studio *a) {
    double radians = .017453292519943295;
    double polar = 0;
    if (a->pen_down || a->pen_near) {
        double tx = tan(SDL_clamp(a->tilt_x, -89.9, 89.9) * radians);
        double ty = tan(SDL_clamp(a->tilt_y, -89.9, 89.9) * radians);
        polar = atan(hypot(tx, ty)) / radians;
    }
    return lc_response(a->pack, a->force >= 0 ? a->force : a->sheet.settings.v[LC_FORCE], polar);
}
static void place(Studio *a, float x, float y) {
    a->sheet.settings.v[LC_CAP_X] = SDL_clamp((x - a->paper.x) * 100 / a->paper.w, -12.f, 112.f);
    a->sheet.settings.v[LC_CAP_Y] = SDL_clamp((y - a->paper.y) * 100 / a->paper.h, -12.f, 112.f);
    a->modified = true;
}
static void start(Studio *a, float x, float y, double when) {
    nk_input_motion(&a->nk, (int)x, (int)y);
    nk_input_button(&a->nk, NK_BUTTON_LEFT, (int)x, (int)y, 1);
    if (a->inspect == 2)
        return;
    if (a->menu || (a->mobile && a->drawer) || !inside(a->board, x, y) || !inside(a->paper, x, y) ||
        a->dragging)
        return;
    if (a->inspect == 1) {
        a->inspect_x = mm_x(a, x);
        a->inspect_y = mm_y(a, y);
        a->inspect_span = 8;
        for (unsigned n = 0; n < a->sheet.beads.count; n++) {
            LcBead *b = &a->sheet.beads.items[n];
            if (hypot(a->inspect_x - b->x, a->inspect_y - b->y) <=
                b->radius + 2 * a->sheet.width_mm / a->sheet.w) {
                a->inspect_x = b->x;
                a->inspect_y = b->y;
                a->inspect_span = fmax(1.5, 4 * b->radius);
                break;
            }
        }
        a->inspect = 2;
        a->view_angle = 16;
        a->inspect_refresh = true;
        a->view_azimuth = 0;
        a->accum = 0;
        return;
    }
    if (!lc_encode(&a->sheet, &a->pending))
        return;
    a->advance_ticks = 0;
    a->dragging = true;
    a->last_x = mm_x(a, x);
    a->last_y = mm_y(a, y);
    a->last_stamp = when;
    a->idle_seconds = 0;
    a->drop_stroke = a->drop_next;
    a->drop_next = false;
    if (a->drop_stroke)
        lc_water_drop(&a->sheet, a->last_x, a->last_y, a->sheet.settings.v[LC_DROP_VOLUME]);
    else if (a->move_cap)
        place(a, x, y);
    else {
        lc_mark(&a->sheet, a->last_x, a->last_y, pressure(a), a->tilt, 1. / LC_HZ, 0);
        if (a->audio)
            SDL_PutAudioStreamData(a->audio, a->sound, (int)a->sound_size);
    }
}
static void move(Studio *a, float x, float y, double when) {
    nk_input_motion(&a->nk, (int)x, (int)y);
    if (!a->dragging || a->drop_stroke)
        return;
    if (a->move_cap) {
        place(a, x, y);
        return;
    }
    double nx = mm_x(a, x), ny = mm_y(a, y);
    if (nx != a->last_x || ny != a->last_y) {
        lc_line(&a->sheet, a->last_x, a->last_y, nx, ny, pressure(a), a->tilt,
                SDL_clamp(when - a->last_stamp, .001, .1));
        a->last_x = nx;
        a->last_y = ny;
        a->last_stamp = when;
        a->idle_seconds = 0;
    }
}
static void finish(Studio *a, float x, float y, bool cancel) {
    nk_input_button(&a->nk, NK_BUTTON_LEFT, (int)x, (int)y, 0);
    if (!a->dragging)
        return;
    if (cancel) {
        lc_decode(&a->sheet, a->pending.data, a->pending.size);
        lc_free_bytes(&a->pending);
    } else {
        lc_commit_snapshot(&a->history, a->pending);
        a->pending = (LcBytes){0};
        a->modified = true;
    }
    a->dragging = false;
}
static void zoom_at(Studio *a, float x, float y, float factor) {
    float before = a->zoom;
    a->zoom = SDL_clamp(before * factor, .65f, 6.f);
    float scale = a->zoom / before, dx = x - a->board.x - a->board.w * .5f,
          dy = y - a->board.y - a->board.h * .5f;
    a->pan_x = dx + (a->pan_x - dx) * scale;
    a->pan_y = dy + (a->pan_y - dy) * scale;
    lc_update_view(a);
}
static void touch(Studio *a, const SDL_TouchFingerEvent *f) {
    if (f->touchID == SDL_PEN_TOUCHID || f->touchID == SDL_MOUSE_TOUCHID || a->pen_near || a->pen_down)
        return;
    float x = f->x * a->w, y = f->y * a->h;
    int i = 0;
    while (i < a->active_contacts && a->fingers[i] != f->fingerID)
        i++;
    if (f->type == SDL_EVENT_FINGER_DOWN) {
        if (i != a->active_contacts || i == 2)
            return;
        a->fingers[i] = f->fingerID;
        a->fx[i] = x;
        a->fy[i] = y;
        a->active_contacts++;
        if (i == 0) {
            a->touch_ui =
                a->inspect == 2 || (a->mobile && a->drawer) || a->menu || !inside(a->board, x, y);
            a->touch_scroll = false;
            a->touch_start_y = a->touch_last_y = y;
            a->force = -1;
            a->tilt = 0;
            start(a, x, y, instant(f->timestamp));
        } else {
            finish(a, x, y, true);
            a->nav = true;
            a->pinch = fmaxf(1, hypotf(x - a->fx[0], y - a->fy[0]));
            a->mid_x = (x + a->fx[0]) * .5f;
            a->mid_y = (y + a->fy[0]) * .5f;
        }
    } else if (i < a->active_contacts) {
        a->fx[i] = x;
        a->fy[i] = y;
        if (f->type == SDL_EVENT_FINGER_MOTION) {
            if (!a->nav && a->touch_ui && fabsf(y - a->touch_start_y) > 7) {
                if (!a->touch_scroll)
                    nk_input_button(&a->nk, NK_BUTTON_LEFT, -100, -100, 0);
                nk_input_motion(&a->nk, (int)x, (int)y);
                nk_input_scroll(&a->nk, nk_vec2(0, (y - a->touch_last_y) / 22));
                a->touch_scroll = true;
            } else if (!a->nav && !a->touch_scroll)
                move(a, x, y, instant(f->timestamp));
            else if (a->nav && !a->inspect && a->active_contacts == 2) {
                float d = fmaxf(1, hypotf(a->fx[0] - a->fx[1], a->fy[0] - a->fy[1]));
                float mx = (a->fx[0] + a->fx[1]) * .5f, my = (a->fy[0] + a->fy[1]) * .5f;
                zoom_at(a, a->mid_x, a->mid_y, d / a->pinch);
                a->pan_x += mx - a->mid_x;
                a->pan_y += my - a->mid_y;
                a->pinch = d;
                a->mid_x = mx;
                a->mid_y = my;
                lc_update_view(a);
            }
            a->touch_last_y = y;
        } else {
            if (!a->nav && !a->touch_scroll)
                finish(a, x, y, f->type == SDL_EVENT_FINGER_CANCELED);
            a->active_contacts--;
            if (i < a->active_contacts) {
                a->fingers[i] = a->fingers[1];
                a->fx[i] = a->fx[1];
                a->fy[i] = a->fy[1];
            }
            if (!a->active_contacts)
                a->nav = false;
        }
    }
}
void lc_advance(Studio *a, double seconds) {
    if (a->inspect)
        return;
    if (a->advance_ticks) {
        Uint64 start = SDL_GetTicksNS();
        do {
            if (a->advance_ticks >= LC_HZ && (a->sheet.oil.count || a->sheet.film.count) &&
                !a->sheet.beads.count && lc_rect_empty(a->sheet.active)) {
                unsigned step = a->sheet.oil.count && !a->sheet.film.count && !a->sheet.oil.mobile
                                    ? SDL_min(300u, a->advance_ticks / LC_HZ)
                                    : 1;
                lc_advance_seconds(&a->sheet, step);
                a->advance_ticks -= step * LC_HZ;
            } else {
                lc_step(&a->sheet);
                a->advance_ticks--;
            }
        } while (a->advance_ticks && SDL_GetTicksNS() - start < 6000000);
        a->modified = true;
        if (!a->advance_ticks)
            SDL_strlcpy(a->status, "Time advance complete", sizeof a->status);
        return;
    }
    if (a->sheet.paused || a->nav || seconds <= 0)
        return;
    a->accum += fmin(seconds, .25);
    while (a->accum + 1e-9 >= 1. / LC_HZ) {
        if (a->dragging && !a->move_cap && !a->drop_stroke && a->idle_seconds >= 1. / LC_HZ)
            lc_mark(&a->sheet, a->last_x, a->last_y, pressure(a), a->tilt, 1. / LC_HZ, 0);
        a->idle_seconds += 1. / LC_HZ;
        if (a->sheet.oil.count || a->sheet.beads.count || a->sheet.film.count ||
            !lc_rect_empty(a->sheet.active))
            a->modified = true;
        lc_step(&a->sheet);
        a->accum -= 1. / LC_HZ;
    }
}
static void key(Studio *a, const SDL_KeyboardEvent *k) {
    bool down = k->type == SDL_EVENT_KEY_DOWN, ctrl = (k->mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0;
    if (!k->repeat && down && ctrl) {
        if (k->key == SDLK_Z)
            lc_action(a, k->mod & SDL_KMOD_SHIFT ? "redo" : "undo");
        if (k->key == SDLK_Y)
            lc_action(a, "redo");
        if (k->key == SDLK_S)
            lc_action(a, "save");
        if (k->key == SDLK_O)
            lc_dialog(a, LC_PROJECT, false);
    }
    const SDL_Keycode keys[] = {SDLK_BACKSPACE, SDLK_DELETE, SDLK_LEFT, SDLK_RIGHT,  SDLK_HOME,
                                SDLK_END,       SDLK_RETURN, SDLK_TAB,  SDLK_LSHIFT, SDLK_RSHIFT};
    const enum nk_keys nkkeys[] = {NK_KEY_BACKSPACE,  NK_KEY_DEL,      NK_KEY_LEFT,  NK_KEY_RIGHT,
                                   NK_KEY_TEXT_START, NK_KEY_TEXT_END, NK_KEY_ENTER, NK_KEY_TAB,
                                   NK_KEY_SHIFT,      NK_KEY_SHIFT};
    for (size_t i = 0; i < SDL_arraysize(keys); i++)
        if (k->key == keys[i])
            nk_input_key(&a->nk, nkkeys[i], down);
    if (k->key == SDLK_ESCAPE && down) {
        a->inspect = a->kit_menu = a->menu = a->drawer = a->move_cap = a->drop_next = 0;
        finish(a, 0, 0, true);
    }
}
static void device_mode(Studio *a, bool touch_mode) {
    if (a->touch_mode != touch_mode) {
        a->touch_mode = touch_mode;
        lc_layout(a, a->w, a->h);
    }
}
static bool real_mouse(SDL_MouseID id) {
    return id != SDL_TOUCH_MOUSEID && id != SDL_PEN_MOUSEID;
}
void lc_event(Studio *a, const SDL_Event *e) {
    switch (e->type) {
    case SDL_EVENT_QUIT:
        a->quit = true;
        break;
    case SDL_EVENT_WINDOW_RESIZED:
        lc_layout(a, e->window.data1, e->window.data2);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        finish(a, 0, 0, true);
        a->nav = a->pen_near = a->pen_down = false;
        a->active_contacts = 0;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (real_mouse(e->button.which) && e->button.button == SDL_BUTTON_LEFT) {
            if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                device_mode(a, false);
                a->force = -1;
                a->tilt = 0;
                start(a, e->button.x, e->button.y, instant(e->button.timestamp));
            } else
                finish(a, e->button.x, e->button.y, false);
        }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (real_mouse(e->motion.which))
            move(a, e->motion.x, e->motion.y, instant(e->motion.timestamp));
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (!a->inspect && inside(a->board, e->wheel.mouse_x, e->wheel.mouse_y) && !a->drawer &&
            !a->menu)
            zoom_at(a, e->wheel.mouse_x, e->wheel.mouse_y, powf(1.12f, e->wheel.y));
        else
            nk_input_scroll(&a->nk, nk_vec2(e->wheel.x, e->wheel.y));
        break;
    case SDL_EVENT_FINGER_DOWN:
        if (e->tfinger.touchID != SDL_PEN_TOUCHID && e->tfinger.touchID != SDL_MOUSE_TOUCHID &&
            !a->pen_down && !a->pen_near)
            device_mode(a, true);
        touch(a, &e->tfinger);
        break;
    case SDL_EVENT_FINGER_MOTION:
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
        touch(a, &e->tfinger);
        break;
    case SDL_EVENT_PEN_PROXIMITY_IN:
        if (a->active_contacts)
            finish(a, 0, 0, true);
        a->active_contacts = 0;
        a->nav = false;
        a->pen_near = true;
        break;
    case SDL_EVENT_PEN_PROXIMITY_OUT:
        a->pen_near = false;
        a->pen_down = false;
        a->force = -1;
        finish(a, 0, 0, false);
        break;
    case SDL_EVENT_PEN_DOWN:
        device_mode(a, false);
        if (a->active_contacts) {
            finish(a, 0, 0, true);
            a->active_contacts = 0;
            a->nav = false;
        }
        a->pen_down = true;
        start(a, e->ptouch.x, e->ptouch.y, instant(e->ptouch.timestamp));
        break;
    case SDL_EVENT_PEN_UP:
        a->pen_down = false;
        finish(a, e->ptouch.x, e->ptouch.y, false);
        break;
    case SDL_EVENT_PEN_MOTION:
        move(a, e->pmotion.x, e->pmotion.y, instant(e->pmotion.timestamp));
        break;
    case SDL_EVENT_PEN_AXIS:
        if (e->paxis.axis == SDL_PEN_AXIS_PRESSURE)
            a->force = e->paxis.value;
        if (e->paxis.axis == SDL_PEN_AXIS_XTILT)
            a->tilt_x = e->paxis.value;
        if (e->paxis.axis == SDL_PEN_AXIS_YTILT)
            a->tilt_y = e->paxis.value;
        a->tilt = (a->tilt_x || a->tilt_y) ? atan2(a->tilt_y, a->tilt_x) * 57.295779513 : 0;
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        key(a, &e->key);
        break;
    case SDL_EVENT_TEXT_INPUT:
        for (const char *p = e->text.text; *p;) {
            Uint32 ch = SDL_StepUTF8(&p, NULL);
            nk_input_unicode(&a->nk, ch);
        }
        break;
    case SDL_EVENT_USER:
        lc_file_result(a, e->user.code % 8, e->user.data1, e->user.code >= 8);
        SDL_free(e->user.data1);
        break;
    default:
        break;
    }
}
