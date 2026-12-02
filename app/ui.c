#include "studio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct nk_color rgb(int r, int g, int b) {
    return nk_rgb(r, g, b);
}
static struct nk_color forest(void) {
    return rgb(37, 66, 55);
}
static struct nk_color paper(void) {
    return rgb(249, 247, 240);
}
static struct nk_color quiet(void) {
    return rgb(94, 103, 92);
}
static void panel(Studio *a, const char *id, struct nk_rect rect, struct nk_color bg, nk_flags flags) {
    struct nk_context *n = &a->nk;
    n->style.window.fixed_background = nk_style_item_color(bg);
    nk_window_set_bounds(n, id, rect);
    nk_begin(n, id, rect, flags);
}
static void font(Studio *a, struct nk_font *f) {
    nk_style_set_font(&a->nk, &f->handle);
}
static void theme(Studio *a) {
    struct nk_context *n = &a->nk;
    struct nk_color palette[NK_COLOR_COUNT];
    for (int i = 0; i < NK_COLOR_COUNT; i++)
        palette[i] = rgb(230, 232, 220);
    palette[NK_COLOR_TEXT] = forest();
    palette[NK_COLOR_WINDOW] = paper();
    palette[NK_COLOR_HEADER] = forest();
    palette[NK_COLOR_BORDER] = rgb(204, 207, 192);
    palette[NK_COLOR_BUTTON] = rgb(234, 236, 225);
    palette[NK_COLOR_BUTTON_HOVER] = rgb(216, 225, 209);
    palette[NK_COLOR_BUTTON_ACTIVE] = rgb(195, 210, 187);
    palette[NK_COLOR_SLIDER] = rgb(210, 215, 196);
    palette[NK_COLOR_SLIDER_CURSOR] = forest();
    palette[NK_COLOR_SLIDER_CURSOR_HOVER] = rgb(67, 94, 71);
    palette[NK_COLOR_SLIDER_CURSOR_ACTIVE] = forest();
    palette[NK_COLOR_SCROLLBAR] = paper();
    palette[NK_COLOR_SCROLLBAR_CURSOR] = rgb(201, 204, 187);
    palette[NK_COLOR_EDIT] = rgb(242, 242, 231);
    palette[NK_COLOR_EDIT_CURSOR] = forest();
    nk_style_from_table(n, palette);
    n->style.button.rounding = 4;
    n->style.button.border = 0;
    n->style.button.padding = nk_vec2(4, 3);
    n->style.window.scrollbar_size = nk_vec2(6, 6);
    n->style.window.spacing = nk_vec2(6, 5);
    n->style.window.padding = nk_vec2(0, 0);
    n->style.edit.rounding = 3;
    font(a, a->body);
}
static void pos(struct nk_context *n, float x, float y, float w, float h) {
    nk_layout_space_push(n, nk_rect(x, y, w, h));
}
static bool button(Studio *a, const char *label, bool selected, bool dark) {
#ifdef LC_TEST_DRIVER
    if (a->control_count < 128) {
        int i = a->control_count++;
        SDL_strlcpy(a->controls[i].label, label, 64);
        a->controls[i].rect = nk_widget_bounds(&a->nk);
    }
#endif
    struct nk_style_button b = a->nk.style.button;
    if (selected || dark) {
        b.normal = nk_style_item_color(dark ? rgb(54, 79, 66) : forest());
        b.hover = nk_style_item_color(rgb(70, 96, 79));
        b.active = nk_style_item_color(rgb(45, 76, 58));
        b.text_normal = b.text_hover = b.text_active = rgb(248, 246, 233);
    }
    return nk_button_label_styled(&a->nk, &b, label) != 0;
}
static void header(Studio *a) {
    struct nk_context *n = &a->nk;
    panel(a, "header", nk_rect(0, 0, (float)a->w, 60), forest(), NK_WINDOW_NO_SCROLLBAR);
    nk_layout_space_begin(n, NK_STATIC, 60, 8);
    float left = a->w < 430 ? 12 : 22;
    pos(n, left, 8, a->mobile ? 158 : 210, 43);
    font(a, a->title);
    nk_label_colored(n, "Liquid Color", NK_TEXT_LEFT, rgb(253, 246, 222));
    font(a, a->body);
    int end = a->w - 12;
    if (a->mobile) {
        pos(n, end - 57, 11, 57, 38);
        if (button(a, a->drawer ? "Close" : "Tools", false, true)) {
            a->drawer = !a->drawer;
            a->menu = 0;
        }
        end -= 63;
    }
    pos(n, end - 57, 11, 57, 38);
    if (button(a, "File", false, true)) {
        a->menu = !a->menu;
        a->drawer = 0;
    }
    end -= 63;
    if (a->w >= 355) {
        pos(n, end - 57, 11, 57, 38);
        if (button(a, "Undo", false, true))
            lc_action(a, "undo");
        end -= 63;
    }
    if (!a->mobile) {
        pos(n, end - 60, 11, 60, 38);
        if (button(a, "Redo", false, true))
            lc_action(a, "redo");
        pos(n, end - 124, 11, 58, 38);
        if (button(a, "Save", false, true))
            lc_action(a, "save");
        pos(n, 235, 16, 165, 27);
        font(a, a->small);
        nk_label_colored(n,
                         a->sheet.settings.medium == LC_OIL       ? "OIL STUDIO"
                         : a->sheet.settings.medium == LC_ACRYLIC ? "ACRYLIC STUDIO"
                         : a->sheet.settings.medium               ? "WATERCOLOR STUDIO"
                                                                  : "FOUNTAIN PEN STUDIO",
                         NK_TEXT_LEFT, rgb(186, 202, 177));
    }
    nk_layout_space_end(n);
    nk_end(n);
    font(a, a->body);
}
static void section(Studio *a, const char *title) {
    font(a, a->small);
    nk_layout_row_dynamic(&a->nk, 20, 1);
    nk_label_colored(&a->nk, title, NK_TEXT_LEFT, quiet());
    font(a, a->body);
}
static struct nk_color ink_color(int ink) {
    return ink == 0 ? rgb(43, 69, 100) : ink == 1 ? rgb(54, 52, 48) : rgb(164, 112, 39);
}
static void sample(Studio *a) {
    struct nk_context *n = &a->nk;
    struct nk_rect r;
    nk_layout_row_dynamic(n, 52, 1);
    nk_widget(&r, n);
    struct nk_command_buffer *c = nk_window_get_canvas(n);
    nk_fill_rect(c, r, 4, rgb(239, 235, 220));
    const struct nk_color paints[] = {rgb(166, 65, 112), rgb(59, 73, 137), rgb(187, 151, 35)};
    struct nk_color ink = a->sheet.settings.medium ? paints[a->sheet.settings.ink]
                                                   : ink_color((int)a->sheet.settings.ink);
    if (a->sheet.settings.medium == LC_ACRYLIC) {
        const struct nk_color body[] = {rgb(160, 63, 46), rgb(61, 94, 164), rgb(177, 134, 54)};
        ink = body[a->sheet.settings.ink];
    }
    if (a->sheet.settings.medium == LC_OIL) {
        const struct nk_color oils[] = {rgb(55, 70, 152), rgb(158, 69, 48), rgb(225, 225, 220)};
        ink = oils[a->sheet.settings.ink];
    }
    float weight =
        (float)a->sheet.settings.v[a->sheet.settings.medium ? LC_BRUSH_WIDTH : LC_TIP] * 1.8f + 1;
    float x = r.x + 13, y = r.y + 31, w = r.w - 27;
    for (int i = 0; i < 4; i++) {
        float f = i / 4.f;
        nk_stroke_curve(c, x + f * w, y, x + (f + .17f) * w, y - 49, x + (f + .13f) * w, y + 22,
                        x + (f + .24f) * w, y - 2, weight, ink);
    }
    nk_stroke_line(c, x + 12, y + 7, x + w - 5, y + 4, weight * .55f, ink);
}
static void choices(Studio *a, int g, const char *title) {
    section(a, title);
    int count = a->pack->count[g], visible = 0;
    bool all_papers = g == LC_PAPER &&
                      (a->more_supplies || lc_first_preset(a->pack, g, a->sheet.settings.medium) < 0);
    for (int i = 0; i < count; i++) {
        const LcPreset *p = &a->pack->presets[g][i];
        visible +=
            ((all_papers || p->medium == a->sheet.settings.medium) && (!p->extra || a->more_supplies));
    }
    int cols = g == LC_INK && visible == 3 ? 3 : 2;
    nk_layout_row_dynamic(&a->nk, 32, cols);
    for (int i = 0; i < count; i++) {
        const LcPreset *p = &a->pack->presets[g][i];
        if ((!all_papers && p->medium != a->sheet.settings.medium) || (p->extra && !a->more_supplies))
            continue;
        bool active = !strcmp(p->id, a->sheet.settings.ids[g]);
        const char *label = p->label;
        if (g == LC_INK && cols == 3) {
            if (p->medium && !strcmp(label, "Hansa yellow"))
                label = "Yellow";
            else if (!strcmp(label, "Midnight blue"))
                label = "Midnight";
            else if (!strcmp(label, "Carbon black"))
                label = "Carbon";
            else if (!strcmp(label, "Antique gold"))
                label = "Gold";
        }
        if (button(a, label, active, false))
            lc_select(a, g, i);
    }
}
static const char *group_names[] = {"Nib & feed", "Ink", "Paper & support", "Room & light"};
static const char *source_note(Studio *a, int k) {
    const LcSettings *s = &a->sheet.settings;
    if (strcmp(a->pack->id, "studio"))
        return "Defined by local pack";
    if (k >= LC_KR && k <= LC_SB)
        return s->medium == LC_OIL       ? "Estimated oil pigment optics"
               : s->medium == LC_ACRYLIC ? "Estimated acrylic pigment optics"
                                         : "Curtis Fig. 5, synthetic reference";
    if (k == LC_OIL_BINDER || k == LC_OIL_YIELD || k == LC_OIL_DAYS)
        return !strcmp(s->ids[1], "oil-ultramarine") ? "Ranquet et al., ultramarine study"
                                                     : "Estimated oil formulation";
    if (k == LC_MFFT)
        return "Estimated from 10 C application guidance";
    if (k == LC_PAINT_VISC)
        return "Heavy Body range at 100 rpm";
    if (k == LC_TIP)
        return !strcmp(s->ids[0], "stub") ? "Nominal 1.1 mm manufacturer size"
                                          : "Estimated nib geometry";
    if (k == LC_TENSION || k == LC_VISCOSITY)
        return s->ink == 0 ? "Rice-ink proxy, error unreported" : "Estimated for this ink";
    return lc_parameters[k].source;
}
static bool relevant(const Studio *a, int k) {
    if (k < 0 || (int)lc_parameters[k].group != a->group)
        return false;
    bool brush = a->sheet.settings.medium;
    if (k >= LC_ADVANCING)
        return !brush;
    if (k == LC_WEAVE_MM)
        return true;
    if (k >= LC_OIL_BINDER)
        return a->sheet.settings.medium == LC_OIL;
    if (k >= LC_GROUND_R)
        return true;
    if (k >= LC_SOLIDS)
        return a->sheet.settings.medium == LC_ACRYLIC;
    if (a->sheet.settings.medium >= LC_ACRYLIC &&
        (k == LC_LIFTABLE || k == LC_GRANULATION || k == LC_VISCOSITY || k == LC_ACTIVITY ||
         k == LC_CONCENTRATION))
        return false;
    if (k >= LC_BRUSH_WIDTH && k <= LC_GRANULATION)
        return brush;
    if (k >= LC_KR)
        return brush;
    if (k >= LC_FLAKE_LOAD)
        return !brush;
    if (brush && a->group == LC_NIB)
        return k == LC_ASPECT || k == LC_ANGLE || k == LC_FORCE;
    return !brush || (k != LC_STAIN && k != LC_TENSION);
}
static void inspector(Studio *a) {
    struct nk_context *n = &a->nk;
    section(a, "PHYSICAL SETTINGS");
    nk_layout_row_dynamic(n, 32, 2);
    for (int i = 0; i < 4; i++)
        if (button(a, a->sheet.settings.medium && i < 2 ? (i == 0 ? "Brush" : "Paint") : group_names[i],
                   a->group == i, false)) {
            a->group = i;
            a->param = -1;
            a->number_for = -1;
        }
    if (!relevant(a, a->param)) {
        a->param = 0;
        while (!relevant(a, a->param))
            a->param++;
    }
    int k = a->param;
    const LcParameter *p = &lc_parameters[k];
    nk_layout_row_begin(n, NK_STATIC, 30, 3);
    float width = nk_window_get_content_region(n).w;
    nk_layout_row_push(n, 30);
    bool prev = button(a, "<", false, false);
    nk_layout_row_push(n, SDL_max(48, width - 75));
    nk_label(n, p->label, NK_TEXT_CENTERED);
    nk_layout_row_push(n, 30);
    bool next = button(a, ">", false, false);
    nk_layout_row_end(n);
    if (prev || next) {
        do {
            k = (k + (next ? 1 : LC_PARAMS - 1)) % LC_PARAMS;
        } while (!relevant(a, k));
        a->param = k;
        p = &lc_parameters[k];
    }
    double value = a->sheet.settings.v[k];
    float f = (float)value;
    nk_layout_row_dynamic(n, 23, 1);
    if (nk_slider_float(n, (float)p->low, &f, (float)p->high, (float)((p->high - p->low) / 200))) {
        lc_edit(a, k, f);
        value = f;
        a->number_for = -1;
    }
    if (a->number_for != k) {
        snprintf(a->number, sizeof a->number, "%.5g", value);
        a->number_for = k;
    }
    nk_layout_row_dynamic(n, 32, 2);
    nk_flags edited = 0;
#ifdef __EMSCRIPTEN__
    if (a->mobile) {
        if (button(a, a->number, false, false))
            lc_soft_editor(a, k);
    } else
#endif
        edited = nk_edit_string_zero_terminated(n, NK_EDIT_FIELD | NK_EDIT_SIG_ENTER, a->number,
                                                sizeof a->number, nk_filter_float);
    char apply[80];
    snprintf(apply, sizeof apply, "Apply   %s", p->unit);
    if (button(a, apply, false, false) || (edited & NK_EDIT_COMMITED)) {
        char *end = NULL;
        double v = strtod(a->number, &end);
        if (end != a->number && !*end)
            lc_edit(a, k, v);
        else
            SDL_strlcpy(a->status, "Enter a numeric value.", sizeof a->status);
        a->number_for = -1;
    }
    LcSettings reference = a->sheet.settings;
    if (a->group < 3)
        lc_choose(a->pack, &reference, a->group,
                  lc_find_preset(a->pack, a->group, reference.ids[a->group]));
    else
        reference.v[k] = p->initial;
    char range[110];
    snprintf(range, sizeof range, "%.3g to %.4g %s   /   Default %.4g", p->low, p->high, p->unit,
             reference.v[k]);
    font(a, a->small);
    nk_layout_row_dynamic(n, 19, 1);
    nk_label_colored(n, range, NK_TEXT_LEFT, quiet());
    nk_label_colored(n,
                     value != reference.v[k] ? "Artist edit of the selected preset" : source_note(a, k),
                     NK_TEXT_LEFT, quiet());
    font(a, a->body);
    nk_layout_row_dynamic(n, 31, 2);
    if (button(a, "Reset group", false, false))
        lc_action(a, "reset");
    if (button(a, "Compare strokes", false, false))
        lc_action(a, "compare");
    if (a->group == LC_ROOM) {
        nk_layout_row_dynamic(n, 32, 1);
        if (button(a, a->move_cap ? "Finish placing cap" : "Move pen cap", false, false))
            lc_action(a, "cap");
    }
    section(a, "PERSONAL PRESET");
    nk_layout_row_dynamic(n, 32, 1);
#ifdef __EMSCRIPTEN__
    if (a->mobile) {
        if (button(a, a->preset_name, false, false))
            lc_soft_editor(a, -1);
    } else
#endif
        nk_edit_string_zero_terminated(n, NK_EDIT_FIELD, a->preset_name, sizeof a->preset_name,
                                       nk_filter_default);
    nk_layout_row_dynamic(n, 32, 2);
    if (button(a, "Save copy", false, false))
        lc_action(a, "copy");
    if (button(a, "Load copy", false, false))
        lc_action(a, "personal");
}
static void tools_panel(Studio *a) {
    struct nk_context *n = &a->nk;
    float w = a->mobile ? (float)SDL_min(a->w, 348) : a->w - a->board.w;
    n->style.window.padding = nk_vec2(16, 12);
    panel(a, "tools", nk_rect(a->w - w, 60, w, (float)a->h - 90), paper(), 0);
    font(a, a->title);
    bool brush = a->sheet.settings.medium;
    LcMedium medium = a->sheet.settings.medium;
    bool acrylic = medium == LC_ACRYLIC;
    LcMedium first = acrylic ? LC_WATERCOLOR : LC_ACRYLIC;
    LcMedium second = brush ? LC_PEN : LC_WATERCOLOR;
    nk_layout_row_begin(n, NK_DYNAMIC, 42, 3);
    nk_layout_row_push(n, .30f);
    bool oil = medium == LC_OIL;
    font(a, a->body);
    if (button(a, "Media", a->kit_menu, false))
        a->kit_menu = !a->kit_menu;
    const char *names[] = {"Fountain pen", "Watercolor", "Acrylic", "Oil"};
    const char *actions[] = {"pen", "watercolor", "acrylic", "oil"};
    LcMedium alternatives[] = {first, second};
    for (int k = 0; k < 2; k++) {
        LcMedium target = alternatives[k];
        nk_layout_row_push(n, k == 0 ? .29f : .38f);
        if (lc_first_preset(a->pack, LC_NIB, target) >= 0) {
            if (button(a, names[target], false, false))
                lc_action(a, actions[target]);
        } else
            nk_spacing(n, 1);
    }
    nk_layout_row_end(n);
    if (a->kit_menu) {
        nk_layout_row_dynamic(n, 34, 2);
        for (int k = 0; k < LC_MEDIA; k++)
            if (lc_first_preset(a->pack, LC_NIB, (LcMedium)k) >= 0 &&
                button(a, names[k], medium == (LcMedium)k, false))
                lc_action(a, actions[k]);
    }
    sample(a);
    choices(a, 0, brush ? "BRUSH" : "NIB");
    choices(a, 1, oil ? "OIL PAINT" : acrylic ? "ACRYLIC PAINT" : brush ? "WATERCOLOR" : "INK");
    choices(a, 2, oil ? "CANVAS" : acrylic ? "GROUND" : "PAPER");
    if (brush) {
        char load[80];
        snprintf(load, sizeof load, "BRUSH LOAD   %.1f / %.0f uL",
                 oil       ? lc_oil_volume(&a->sheet.oil.brush)
                 : acrylic ? lc_acrylic_volume(&a->sheet.film.brush)
                           : a->sheet.tools.water,
                 a->sheet.settings.v[LC_BRUSH_CAP]);
        section(a, load);
        nk_layout_row_dynamic(n, 32, 2);
        const char *labels[] = {"Load paint", oil ? "Thinner" : "Clean water",
                                oil ? "Dry brush" : "Damp lift", oil ? "Wipe brush" : "Rinse"};
        const char *actions[] = {"paint", "water", "lift", "rinse"};
        for (int i = 0; i < 4; i++)
            if (button(a, labels[i], (int)a->sheet.tools.mode == i, false))
                lc_action(a, actions[i]);
        nk_layout_row_dynamic(n, 30, 1);
        if (!oil && button(a, "Water drop", a->drop_next, false))
            lc_action(a, "drop");
        if (acrylic || oil) {
            if (a->advance_ticks) {
                if (button(a, "Stop advancing time", false, false))
                    lc_action(a, "stop-time");
            } else {
                nk_layout_row_dynamic(n, 30, 2);
                if (button(a, oil ? "Advance 1 hour" : "Advance 1 min", false, false))
                    lc_action(a, oil ? "hour" : "minute");
                if (button(a, oil ? "Advance 1 day" : "Advance 10 min", false, false))
                    lc_action(a, oil ? "day" : "ten-minutes");
            }
        }
    } else {
        section(a, "PEN RESERVOIR");
        double volume = a->sheet.ledger.cartridge + a->sheet.ledger.feed;
        char amount[64];
        snprintf(amount, sizeof amount, "%.1f / %.0f uL", volume, a->sheet.settings.v[LC_CARTRIDGE]);
        nk_layout_row_dynamic(n, 29, 2);
        nk_label(n, amount, NK_TEXT_LEFT);
        if (button(a, "Refill", false, false))
            lc_action(a, "refill");
    }
    nk_layout_row_dynamic(n, 35, 1);
    if (button(a, a->advanced ? "Advanced settings  -" : "Advanced settings  +", a->advanced, false))
        a->advanced = !a->advanced;
    if (a->advanced)
        inspector(a);
    if (!brush || lc_first_preset(a->pack, LC_PAPER, !brush) >= 0) {
        nk_layout_row_dynamic(n, 32, 1);
        if (button(a,
                   a->more_supplies ? "Fewer supplies"
                   : brush          ? "More papers"
                                    : "More nibs & shimmer",
                   false, false))
            a->more_supplies = !a->more_supplies;
    }
    nk_layout_row_dynamic(n, 34, brush ? 1 : 2);
    if (button(a, "Inspect surface", a->inspect != 0, false))
        lc_action(a, "inspect");
    if (!brush && lc_find_preset(a->pack, LC_PAPER, "sized-writing") >= 0 &&
        button(a, "Ink drop study", false, false))
        lc_action(a, "drop-study");
    nk_end(n);
    n->style.window.padding = nk_vec2(0, 0);
}
static void files(Studio *a) {
    struct nk_context *n = &a->nk;
    float w = SDL_min(a->w, 296);
    n->style.window.padding = nk_vec2(16, 12);
    panel(a, "files", nk_rect(a->w - w, 60, w, (float)SDL_min(505, a->h - 90)), paper(), 0);
    font(a, a->title);
    nk_layout_row_dynamic(n, 40, 1);
    nk_label(n, "Sheet", NK_TEXT_LEFT);
    font(a, a->body);
    const char *actions[] = {"save", "reopen", "undo", "redo", "pause", "fit", "advance"};
    const char *labels[] = {"Save in studio",
                            "Reopen saved",
                            "Undo",
                            "Redo",
                            a->sheet.paused ? "Resume drying" : "Pause drying",
                            "Fit sheet",
                            "Advance 1 s"};
    nk_layout_row_dynamic(n, 34, 2);
    for (int i = 0; i < 7; i++)
        if (button(a, labels[i], false, false)) {
            lc_action(a, actions[i]);
            a->menu = false;
        }
    section(a, "PROJECT FILE");
    nk_layout_row_dynamic(n, 32, 2);
    if (button(a, "Open sheet", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_PROJECT, false);
    }
    if (button(a, "Export sheet", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_PROJECT, true);
    }
    section(a, "PNG EXPORT");
    nk_layout_row_dynamic(n, 32, 2);
    if (button(a, "Artwork", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_ART, true);
    }
    if (button(a, "Lit studio", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_SCENE, true);
    }
    section(a, "PRESETS & CONTENT");
    nk_layout_row_dynamic(n, 32, 2);
    if (button(a, "Import preset", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_PRESET, false);
    }
    if (button(a, "Export preset", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_PRESET, true);
    }
    nk_layout_row_dynamic(n, 32, 1);
    if (button(a, "Open Lua pack", false, false)) {
        a->menu = 0;
        lc_dialog(a, LC_PACK, false);
    }
    if (a->local_pack &&
        button(a, a->pack == a->builtin ? "Use local kit" : "Use original kit", false, false)) {
        lc_action(a, a->pack == a->builtin ? "local" : "original");
        a->menu = 0;
    }
    nk_end(n);
    n->style.window.padding = nk_vec2(0, 0);
}
static struct nk_color section_color(const LcSheet *s, double x, double y, double light) {
    int i = (int)SDL_clamp(floor(x * s->w / s->width_mm), 0, s->w - 1);
    int j = (int)SDL_clamp(floor(y * s->w / s->width_mm), 0, s->h - 1);
    unsigned char ink[4];
    lc_ink_sample(s, i, j, x, y, ink);
    return rgb((int)SDL_clamp(ink[0] * s->settings.v[LC_GROUND_R] * light, 0, 255),
               (int)SDL_clamp(ink[1] * s->settings.v[LC_GROUND_G] * light, 0, 255),
               (int)SDL_clamp(ink[2] * s->settings.v[LC_GROUND_B] * light, 0, 255));
}
static void surface_inspector(Studio *a) {
    struct nk_context *n = &a->nk;
    const LcSheet *s = &a->sheet;
    n->style.window.padding = nk_vec2(16, 12);
    panel(a, "surface-inspection", nk_rect(0, 0, (float)a->w, (float)a->h), paper(), 0);
    nk_layout_row_dynamic(n, 38, 2);
    font(a, a->title);
    nk_label(n, "Surface inspection", NK_TEXT_LEFT);
    font(a, a->body);
    if (button(a, "Return to sheet", false, false))
        lc_action(a, "back-to-sheet");
    const LcBead *bead = NULL;
    for (unsigned i = 0; i < s->beads.count; i++)
        if (lc_bead_height(&s->beads.items[i], a->inspect_x, a->inspect_y) > 0) {
            bead = &s->beads.items[i];
            break;
        }
    double span = a->inspect_span, yaw = a->view_azimuth * .017453292519943295, cy = cos(yaw),
           sy = sin(yaw);
    char info[150];
    if (bead)
        snprintf(info, sizeof info,
                 "Ink bead   %.3f uL   |   %.3f mm high   |   %.3f mm wide   |   %.1f deg", bead->water,
                 bead->height, 2 * bead->radius,
                 2 * atan(bead->height / bead->radius) * 57.29577951308232);
    else
        snprintf(info, sizeof info, "Surface at the selected point   %.3f mm above the sheet datum",
                 lc_surface_height(s, a->inspect_x, a->inspect_y));
    nk_layout_row_dynamic(n, 42, 1);
    nk_label_wrap(n, info);
    struct nk_rect r;
    nk_layout_row_dynamic(n, (float)SDL_clamp(a->h * .48, 110, 440), 1);
    nk_widget(&r, n);
    struct nk_command_buffer *c = nk_window_get_canvas(n);
    nk_fill_rect(c, r, 4, rgb(230, 228, 216));
    double scale = fmin((r.w - 24) / span,
                        (r.h - 18) / (.6 * span + lc_surface_height(s, a->inspect_x, a->inspect_y)));
    a->inspect_plot = (Box){r.x, r.y, r.w, r.h};
    a->inspect_scale = scale;
    if (a->view_angle == 0) {
        double cx = r.x + r.w / 2, baseline = r.y + r.h * .78;
        nk_stroke_line(c, (float)(cx - span * scale * .5), (float)baseline,
                       (float)(cx + span * scale * .5), (float)baseline, 1, quiet());
        struct nk_vec2 prev = nk_vec2(0, 0);
        for (int j = 0; j <= 96; j++) {
            double u = span * ((double)j / 96 - .5), x = a->inspect_x + u * cy,
                   y = a->inspect_y + u * sy;
            struct nk_vec2 p = nk_vec2((float)(cx + u * scale),
                                       (float)(baseline - scale * lc_surface_height(s, x, y)));
            if (j) {
                struct nk_color col = section_color(s, x, y, .83);
                nk_fill_triangle(c, prev.x, prev.y, p.x, p.y, p.x, (float)baseline, col);
                nk_fill_triangle(c, prev.x, prev.y, p.x, (float)baseline, prev.x, (float)baseline, col);
                nk_stroke_line(c, prev.x, prev.y, p.x, p.y, 1.7f, forest());
            }
            prev = p;
        }
    }
    snprintf(info, sizeof info,
             "Field %.2f mm   |   True scale   |   View %.0f deg   |   Lamp %.0f deg", span,
             a->view_angle, s->settings.v[LC_LAMP]);
    nk_layout_row_dynamic(n, 38, 1);
    nk_label_wrap(n, info);
    nk_layout_row_dynamic(n, 38, 2);
    if (button(a, "Side section", a->view_angle == 0, false))
        a->view_angle = 0;
    if (button(a, "Oblique view", a->view_angle != 0, false))
        a->view_angle = a->view_angle >= 36 ? 16 : a->view_angle + 18;
    if (button(a, "Rotate view", false, false))
        a->view_azimuth = fmod(a->view_azimuth + 45, 360);
    if (button(a, "Rotate lamp", false, false)) {
        double next = s->settings.v[LC_LAMP] + 45;
        a->sheet.settings.v[LC_LAMP] = next > 180 ? next - 360 : next;
        a->modified = true;
    }
    if (button(a, "Zoom in", false, false))
        a->inspect_span = fmax(.5, span / 1.5);
    if (button(a, "Zoom out", false, false))
        a->inspect_span = fmin(40, span * 1.5);
    nk_end(n);
    n->style.window.padding = nk_vec2(0, 0);
}
void lc_ui(Studio *a) {
#ifdef LC_TEST_DRIVER
    a->control_count = 0;
#endif
    struct nk_context *n = &a->nk;
    theme(a);
    if (a->inspect == 2) {
        surface_inspector(a);
        return;
    }
    Box b = a->board;
    panel(a, "board", nk_rect(b.x, b.y, b.w, b.h), rgb(189, 182, 168),
          NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND | NK_WINDOW_NO_INPUT);
    struct nk_image image = nk_image_id(lc_sheet_texture(a));
    nk_draw_image(nk_window_get_canvas(n), nk_rect(b.x, b.y, b.w, b.h), &image, rgb(255, 255, 255));
    nk_end(n);
    header(a);
    if ((!a->mobile || a->drawer) && !a->menu)
        tools_panel(a);
    if (a->menu)
        files(a);
    panel(a, "status", nk_rect(0, (float)a->h - 30, (float)a->w, 30), rgb(230, 231, 218),
          NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND | NK_WINDOW_NO_INPUT);
    font(a, a->small);
    nk_layout_space_begin(n, NK_STATIC, 30, 2);
    pos(n, 12, 2, (float)a->w * .65f, 23);
    nk_label_colored(n, a->status, NK_TEXT_LEFT, forest());
    char s[120];
    int pi = lc_find_preset(a->pack, LC_PAPER, a->sheet.settings.ids[LC_PAPER]);
    const char *paper_name = pi >= 0 ? a->pack->presets[LC_PAPER][pi].label : "Paper";
    snprintf(s, sizeof s, "%s   /   %.0f%%", a->sheet.paused ? "Drying paused" : paper_name,
             a->zoom * 100);
    pos(n, a->w * .56f, 2, a->w * .44f - 12, 23);
    nk_label_colored(n, s, NK_TEXT_RIGHT, quiet());
    nk_layout_space_end(n);
    nk_end(n);
    font(a, a->body);
}
