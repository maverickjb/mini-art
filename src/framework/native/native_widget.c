#include "native_activity_internal.h"
#include "native_internal.h"
#include "platform_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CENTER_HORIZONTAL | BOTTOM — mirrors Toast.java field default when <init> is skipped. */
#define TOAST_DEFAULT_GRAVITY 0x0051

static int toast_new(Runtime *rt, JavaObject *text, int32_t duration, JValue *result)
{
    JavaObject *toast;
    JValue stored;

    if (result == NULL) {
        return -1;
    }
    toast = java_object_new(rt, "Landroid/widget/Toast;");
    if (toast == NULL) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = text;
    if (java_object_set_field(toast, NULL, "mText", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = duration;
    if (java_object_set_field(toast, NULL, "mDuration", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = TOAST_DEFAULT_GRAVITY;
    if (java_object_set_field(toast, NULL, "mGravity", stored) != 0) {
        return -1;
    }
    /* Match Toast.java / Android toast_y_offset so show() does not invent position. */
    memset(&stored, 0, sizeof(stored));
    stored.i = 0;
    if (java_object_set_field(toast, NULL, "mXOffset", stored) != 0) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = 64;
    if (java_object_set_field(toast, NULL, "mYOffset", stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->l = toast;
    return 0;
}

static int native_toast_make_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    const char *text;
    JavaObject *message;

    if (argc < 3 || result == NULL) {
        return -1;
    }
    text = runtime_resource_string(rt, (uint32_t)args[1].i);
    fprintf(stderr, "Toast.makeText id=%#x -> %s\n", (unsigned)args[1].i,
            text != NULL ? text : "(missing)");
    if (text == NULL) {
        fprintf(stderr, "resource string %#x not found\n", (unsigned)args[1].i);
        return -1;
    }
    message = native_new_string(rt, text);
    if (message == NULL) {
        return -1;
    }
    return toast_new(rt, message, args[2].i, result);
}

static int native_toast_make_char_sequence(Runtime *rt, const JValue *args, uint32_t argc,
                                           JValue *result)
{
    char *encoded = NULL;
    const char *text;

    if (argc < 3 || result == NULL || !java_object_check(args[1].l)) {
        return -1;
    }
    encoded = java_string_utf8(args[1].l);
    text = encoded != NULL ? encoded : "";
    fprintf(stderr, "Toast.makeText %s duration=%d\n", text, args[2].i);
    free(encoded);
    return toast_new(rt, args[1].l, args[2].i, result);
}

static int native_toast_show(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JavaObject *toast;
    JValue stored;
    char *message = NULL;
    int32_t duration = 0;
    int32_t gravity = TOAST_DEFAULT_GRAVITY;
    int32_t x_offset = 0;
    int32_t y_offset = 0;
    int rc;

    (void)rt;
    (void)result;
    if (argc < 1 || !java_object_check(args[0].l)) {
        return -1;
    }
    toast = args[0].l;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(toast, NULL, "mText", &stored) == 0 && java_object_check(stored.l)) {
        message = java_string_utf8(stored.l);
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(toast, NULL, "mDuration", &stored) == 0) {
        duration = stored.i;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(toast, NULL, "mGravity", &stored) == 0) {
        gravity = stored.i;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(toast, NULL, "mXOffset", &stored) == 0) {
        x_offset = stored.i;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(toast, NULL, "mYOffset", &stored) == 0) {
        y_offset = stored.i;
    }
    fprintf(stderr, "Toast.show: %s gravity=%#x\n", message != NULL ? message : "",
            (unsigned)gravity);
    rc = platform_show_toast(message != NULL ? message : "", duration, gravity, x_offset, y_offset);
    free(message);
    if (rc != 0) {
        fprintf(stderr, "toast window failed\n");
        return -1;
    }
    return 0;
}

static int native_surface_view_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    fprintf(stderr, "SurfaceView.<init>\n");
    return 0;
}

static int native_surface_view_get_holder(Runtime *rt, const JValue *args, uint32_t argc,
                                          JValue *result)
{
    JavaObject *view;
    JavaObject *holder;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    view = args[0].l;
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(view, NULL, "holder", &stored);
    if (!java_object_check(stored.l)) {
        holder = java_object_new(rt, "Landroid/view/SurfaceHolder;");
        if (holder == NULL) {
            return -1;
        }
        stored.l = holder;
        if (java_object_set_field(view, NULL, "holder", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "SurfaceView.getHolder\n");
    result->l = stored.l;
    return 0;
}

static int native_surface_holder_get_surface(Runtime *rt, const JValue *args, uint32_t argc,
                                             JValue *result)
{
    JavaObject *holder;
    JavaObject *surface;
    JValue stored;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    holder = args[0].l;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(holder, NULL, "surface", &stored) != 0) {
        return -1;
    }
    if (!java_object_check(stored.l)) {
        surface = java_object_new(rt, "Landroid/view/Surface;");
        if (surface == NULL) {
            return -1;
        }
        stored.l = surface;
        if (java_object_set_field(holder, NULL, "surface", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "SurfaceHolder.getSurface\n");
    result->l = stored.l;
    return 0;
}

static int native_surface_holder_lock_canvas(Runtime *rt, const JValue *args, uint32_t argc,
                                             JValue *result)
{
    JavaObject *holder;
    JavaObject *canvas;
    JValue stored;
    JValue size;

    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    holder = args[0].l;
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(holder, NULL, "canvas", &stored) != 0) {
        return -1;
    }
    if (!java_object_check(stored.l)) {
        canvas = java_object_new(rt, "Landroid/graphics/Canvas;");
        if (canvas == NULL) {
            return -1;
        }
        memset(&size, 0, sizeof(size));
        size.i = 480;
        if (java_object_set_field(canvas, NULL, "width", size) != 0) {
            return -1;
        }
        size.i = 800;
        if (java_object_set_field(canvas, NULL, "height", size) != 0) {
            return -1;
        }
        stored.l = canvas;
        if (java_object_set_field(holder, NULL, "canvas", stored) != 0) {
            return -1;
        }
    }
    fprintf(stderr, "SurfaceHolder.lockCanvas\n");
    result->l = stored.l;
    platform_canvas_begin();
    return 0;
}

static int native_surface_holder_unlock_canvas(Runtime *rt, const JValue *args, uint32_t argc,
                                               JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    fprintf(stderr, "SurfaceHolder.unlockCanvasAndPost\n");
    platform_canvas_post();
    return 0;
}

static int native_canvas_get_width(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "width", &stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = stored.i;
    fprintf(stderr, "Canvas.getWidth %d\n", stored.i);
    return 0;
}

static int native_canvas_get_height(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "height", &stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = stored.i;
    fprintf(stderr, "Canvas.getHeight %d\n", stored.i);
    return 0;
}

static uint32_t paint_argb(JavaObject *paint, uint32_t *second)
{
    JValue field;
    uint32_t color = 0xffffffffu;
    uint32_t other = color;

    memset(&field, 0, sizeof(field));
    if (java_object_get_field(paint, NULL, "shader", &field) == 0 && java_object_check(field.l)) {
        JValue first;
        JValue next;

        memset(&first, 0, sizeof(first));
        memset(&next, 0, sizeof(next));
        java_object_get_field(field.l, NULL, "color0", &first);
        java_object_get_field(field.l, NULL, "color1", &next);
        color = (uint32_t)first.i | 0xff000000u;
        other = (uint32_t)next.i | 0xff000000u;
    } else {
        memset(&field, 0, sizeof(field));
        java_object_get_field(paint, NULL, "color", &field);
        color = (uint32_t)field.i;
        if ((color & 0xff000000u) == 0) {
            color |= 0xff000000u;
        }
        other = color;
    }
    memset(&field, 0, sizeof(field));
    java_object_get_field(paint, NULL, "alpha", &field);
    if (field.i != 0) {
        uint32_t alpha = ((uint32_t)field.i & 0xffu) << 24;
        color = (color & 0x00ffffffu) | alpha;
        other = (other & 0x00ffffffu) | alpha;
    }
    if (second != NULL) {
        *second = other;
    }
    return color;
}

static int native_canvas_draw_rect(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 6 || !java_object_check(args[0].l) || !java_object_check(args[5].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.f = args[1].f;
    if (java_object_set_field(args[0].l, NULL, "left", field) != 0) {
        return -1;
    }
    field.f = args[2].f;
    if (java_object_set_field(args[0].l, NULL, "top", field) != 0) {
        return -1;
    }
    field.f = args[3].f;
    if (java_object_set_field(args[0].l, NULL, "right", field) != 0) {
        return -1;
    }
    field.f = args[4].f;
    if (java_object_set_field(args[0].l, NULL, "bottom", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[5].l;
    if (java_object_set_field(args[0].l, NULL, "paint", field) != 0) {
        return -1;
    }
    {
        uint32_t second = 0;
        uint32_t color = paint_argb(args[5].l, &second);
        platform_canvas_rect(args[1].f, args[2].f, args[3].f, args[4].f, color, second);
    }
    fprintf(stderr, "Canvas.drawRect %g %g %g %g\n", args[1].f, args[2].f, args[3].f, args[4].f);
    return 0;
}

static int native_canvas_draw_round_rect(Runtime *rt, const JValue *args, uint32_t argc,
                                        JValue *result)
{
    JValue edge;
    float left;
    float top;
    float right;
    float bottom;
    float radius;

    (void)rt;
    (void)result;
    if (argc < 5 || !java_object_check(args[0].l) || !java_object_check(args[1].l) ||
        !java_object_check(args[4].l)) {
        return -1;
    }
    memset(&edge, 0, sizeof(edge));
    if (java_object_get_field(args[1].l, NULL, "left", &edge) != 0) {
        return -1;
    }
    left = edge.f;
    if (java_object_get_field(args[1].l, NULL, "top", &edge) != 0) {
        return -1;
    }
    top = edge.f;
    if (java_object_get_field(args[1].l, NULL, "right", &edge) != 0) {
        return -1;
    }
    right = edge.f;
    if (java_object_get_field(args[1].l, NULL, "bottom", &edge) != 0) {
        return -1;
    }
    bottom = edge.f;
    radius = args[2].f < args[3].f ? args[2].f : args[3].f;
    {
        uint32_t second = 0;
        uint32_t color = paint_argb(args[4].l, &second);
        platform_canvas_round_rect(left, top, right, bottom, radius, color, second);
    }
    fprintf(stderr, "Canvas.drawRoundRect %g %g %g %g r=%g\n", left, top, right, bottom, radius);
    return 0;
}

static int native_canvas_draw_line(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;
    float stroke = 1.0f;

    (void)rt;
    (void)result;
    if (argc < 6 || !java_object_check(args[0].l) || !java_object_check(args[5].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    if (java_object_get_field(args[5].l, NULL, "strokeWidth", &field) == 0 && field.f > 0.0f) {
        stroke = field.f;
    }
    {
        uint32_t color = paint_argb(args[5].l, NULL);
        platform_canvas_line(args[1].f, args[2].f, args[3].f, args[4].f, stroke, color);
    }
    fprintf(stderr, "Canvas.drawLine %g %g %g %g\n", args[1].f, args[2].f, args[3].f, args[4].f);
    return 0;
}

static int native_canvas_draw_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;
    char *encoded = NULL;
    const char *text;

    (void)rt;
    (void)result;
    if (argc < 5 || !java_object_check(args[0].l) || !java_object_check(args[1].l) ||
        !java_object_check(args[4].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[1].l;
    if (java_object_set_field(args[0].l, NULL, "text", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.f = args[2].f;
    if (java_object_set_field(args[0].l, NULL, "textX", field) != 0) {
        return -1;
    }
    field.f = args[3].f;
    if (java_object_set_field(args[0].l, NULL, "textY", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[4].l;
    if (java_object_set_field(args[0].l, NULL, "textPaint", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    java_object_get_field(args[4].l, NULL, "textSize", &field);
    encoded = java_string_utf8(args[1].l);
    text = encoded != NULL ? encoded : "";
    platform_canvas_text(text, args[2].f, args[3].f, field.f, paint_argb(args[4].l, NULL));
    fprintf(stderr, "Canvas.drawText %s %g %g size %g\n", text, args[2].f, args[3].f, field.f);
    free(encoded);
    return 0;
}

static int native_surface_is_valid(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    result->i = 1;
    fprintf(stderr, "Surface.isValid 1\n");
    return 0;
}

static int native_motion_get_x(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "x", &stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->f = stored.f;
    return 0;
}

static int native_motion_get_y(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "y", &stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->f = stored.f;
    return 0;
}

static int native_motion_get_action(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "action", &stored) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->i = stored.i;
    return 0;
}

static int native_view_set_focusable(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    fprintf(stderr, "View.setFocusable %d\n", args[1].i != 0);
    return 0;
}

static int native_view_get_system_ui_visibility(Runtime *rt, const JValue *args, uint32_t argc,
                                                JValue *result)
{
    JValue stored;

    (void)rt;
    if (argc < 1 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    java_object_get_field(args[0].l, NULL, "systemUiVisibility", &stored);
    result->i = stored.i;
    fprintf(stderr, "View.getSystemUiVisibility %#x\n", result->i);
    return 0;
}

static int native_view_set_system_ui_visibility(Runtime *rt, const JValue *args, uint32_t argc,
                                                JValue *result)
{
    JValue stored;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "systemUiVisibility", stored) != 0) {
        return -1;
    }
    fprintf(stderr, "View.setSystemUiVisibility %#x\n", args[1].i);
    return 0;
}

static int native_surface_holder_add_callback(Runtime *rt, const JValue *args, uint32_t argc,
                                              JValue *result)
{
    const char *callback_class;
    JValue stored;

    (void)rt;
    (void)result;

    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    stored.l = args[1].l;
    if (java_object_set_field(args[0].l, "Landroid/view/SurfaceHolder;", "mCallback", stored) != 0) {
        return -1;
    }
    callback_class = java_object_class(args[1].l);
    fprintf(stderr, "SurfaceHolder.addCallback %s\n",
            callback_class != NULL ? callback_class : "?");
    return 0;
}

static int native_paint_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    fprintf(stderr, "Paint.<init> %#x\n", (unsigned)args[1].i);
    return 0;
}

static int native_paint_set_shader(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    JValue field;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (args[1].l != NULL && !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "shader", &stored) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[1].l;
    if (java_object_set_field(args[0].l, NULL, "shader", field) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->l = stored.l;
    fprintf(stderr, "Paint.setShader %p\n", args[1].l);
    return 0;
}

static int native_paint_set_text_align(Runtime *rt, const JValue *args, uint32_t argc,
                                       JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[1].l;
    if (java_object_set_field(args[0].l, NULL, "textAlign", field) != 0) {
        return -1;
    }
    fprintf(stderr, "Paint.setTextAlign %p\n", args[1].l);
    return 0;
}

static int native_paint_set_style(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l) || !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[1].l;
    if (java_object_set_field(args[0].l, NULL, "style", field) != 0) {
        return -1;
    }
    fprintf(stderr, "Paint.setStyle %p\n", args[1].l);
    return 0;
}

static int native_paint_set_stroke_width(Runtime *rt, const JValue *args, uint32_t argc,
                                        JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.f = args[1].f;
    if (java_object_set_field(args[0].l, NULL, "strokeWidth", field) != 0) {
        return -1;
    }
    fprintf(stderr, "Paint.setStrokeWidth %g\n", args[1].f);
    return 0;
}

static int native_paint_set_text_size(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.f = args[1].f;
    if (java_object_set_field(args[0].l, NULL, "textSize", field) != 0) {
        return -1;
    }
    fprintf(stderr, "Paint.setTextSize %g\n", args[1].f);
    return 0;
}

static int native_paint_set_color(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "color", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.i = (args[1].i >> 24) & 0xff;
    if (java_object_set_field(args[0].l, NULL, "alpha", field) != 0) {
        return -1;
    }
    fprintf(stderr, "Paint.setColor %#x\n", (unsigned)args[1].i);
    return 0;
}

static int native_paint_set_alpha(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 2 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.i = args[1].i;
    if (java_object_set_field(args[0].l, NULL, "alpha", field) != 0) {
        return -1;
    }
    fprintf(stderr, "Paint.setAlpha %d\n", args[1].i);
    return 0;
}

static float paint_text_size(JavaObject *paint)
{
    JValue field;

    memset(&field, 0, sizeof(field));
    if (java_object_check(paint)) {
        java_object_get_field(paint, NULL, "textSize", &field);
    }
    return field.f;
}

static int native_paint_measure_text(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    char *encoded;
    int width = 0;
    int height = 0;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    encoded = args[1].l != NULL ? java_string_utf8(args[1].l) : NULL;
    platform_text_measure(encoded != NULL ? encoded : "", paint_text_size(args[0].l), args[2].i,
                          &width, &height);
    free(encoded);
    memset(result, 0, sizeof(*result));
    result->f = (float)width;
    (void)height;
    return 0;
}

static int native_paint_measure_text_height(Runtime *rt, const JValue *args, uint32_t argc,
                                            JValue *result)
{
    char *encoded;
    int width = 0;
    int height = 0;

    (void)rt;
    if (argc < 3 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    encoded = args[1].l != NULL ? java_string_utf8(args[1].l) : NULL;
    platform_text_measure(encoded != NULL ? encoded : "", paint_text_size(args[0].l), args[2].i,
                          &width, &height);
    free(encoded);
    memset(result, 0, sizeof(*result));
    result->f = (float)height;
    (void)width;
    return 0;
}

static int native_paint_get_font_metrics(Runtime *rt, const JValue *args, uint32_t argc,
                                         JValue *result)
{
    float ascent = 0.0f;
    float descent = 0.0f;
    float top = 0.0f;
    float bottom = 0.0f;
    float leading = 0.0f;
    JValue field;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    platform_font_metrics(paint_text_size(args[0].l), &ascent, &descent, &top, &bottom, &leading);
    if (java_object_check(args[1].l)) {
        memset(&field, 0, sizeof(field));
        field.f = top;
        java_object_set_field(args[1].l, NULL, "top", field);
        field.f = ascent;
        java_object_set_field(args[1].l, NULL, "ascent", field);
        field.f = descent;
        java_object_set_field(args[1].l, NULL, "descent", field);
        field.f = bottom;
        java_object_set_field(args[1].l, NULL, "bottom", field);
        field.f = leading;
        java_object_set_field(args[1].l, NULL, "leading", field);
    }
    memset(result, 0, sizeof(*result));
    result->f = descent - ascent;
    return 0;
}

static int native_paint_set_typeface(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue stored;
    JValue field;

    (void)rt;
    if (argc < 2 || result == NULL || !java_object_check(args[0].l)) {
        return -1;
    }
    if (args[1].l != NULL && !java_object_check(args[1].l)) {
        return -1;
    }
    memset(&stored, 0, sizeof(stored));
    if (java_object_get_field(args[0].l, NULL, "typeface", &stored) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[1].l;
    if (java_object_set_field(args[0].l, NULL, "typeface", field) != 0) {
        return -1;
    }
    memset(result, 0, sizeof(*result));
    result->l = stored.l;
    fprintf(stderr, "Paint.setTypeface %p\n", args[1].l);
    return 0;
}

static int native_linear_gradient_init(Runtime *rt, const JValue *args, uint32_t argc,
                                       JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 8 || !java_object_check(args[0].l) || !java_object_check(args[7].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.f = args[1].f;
    if (java_object_set_field(args[0].l, NULL, "x0", field) != 0) {
        return -1;
    }
    field.f = args[2].f;
    if (java_object_set_field(args[0].l, NULL, "y0", field) != 0) {
        return -1;
    }
    field.f = args[3].f;
    if (java_object_set_field(args[0].l, NULL, "x1", field) != 0) {
        return -1;
    }
    field.f = args[4].f;
    if (java_object_set_field(args[0].l, NULL, "y1", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.i = args[5].i;
    if (java_object_set_field(args[0].l, NULL, "color0", field) != 0) {
        return -1;
    }
    field.i = args[6].i;
    if (java_object_set_field(args[0].l, NULL, "color1", field) != 0) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.l = args[7].l;
    if (java_object_set_field(args[0].l, NULL, "tileMode", field) != 0) {
        return -1;
    }
    fprintf(stderr, "LinearGradient.<init>\n");
    return 0;
}

static int native_rectf_init(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    (void)rt;
    (void)result;
    if (argc < 1 || !java_object_check(args[0].l)) {
        return -1;
    }
    fprintf(stderr, "RectF.<init>\n");
    return 0;
}

static int native_rectf_set(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    JValue field;

    (void)rt;
    (void)result;
    if (argc < 5 || !java_object_check(args[0].l)) {
        return -1;
    }
    memset(&field, 0, sizeof(field));
    field.f = args[1].f;
    if (java_object_set_field(args[0].l, NULL, "left", field) != 0) {
        return -1;
    }
    field.f = args[2].f;
    if (java_object_set_field(args[0].l, NULL, "top", field) != 0) {
        return -1;
    }
    field.f = args[3].f;
    if (java_object_set_field(args[0].l, NULL, "right", field) != 0) {
        return -1;
    }
    field.f = args[4].f;
    if (java_object_set_field(args[0].l, NULL, "bottom", field) != 0) {
        return -1;
    }
    fprintf(stderr, "RectF.set %g %g %g %g\n", args[1].f, args[2].f, args[3].f, args[4].f);
    return 0;
}

static int native_color_argb(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    unsigned color;

    (void)rt;
    if (argc < 4 || result == NULL) {
        return -1;
    }
    color = ((unsigned)args[0].i << 24) | ((unsigned)args[1].i << 16) | ((unsigned)args[2].i << 8) |
            (unsigned)args[3].i;
    memset(result, 0, sizeof(*result));
    result->i = (int32_t)color;
    fprintf(stderr, "Color.argb %d,%d,%d,%d -> %#x\n", args[0].i, args[1].i, args[2].i, args[3].i,
            color);
    return 0;
}

static int native_color_rgb(Runtime *rt, const JValue *args, uint32_t argc, JValue *result)
{
    unsigned color;

    (void)rt;
    if (argc < 3 || result == NULL) {
        return -1;
    }
    /* Opaque ARGB; even taps in uitest use Color.rgb before Toast.show. */
    color = 0xff000000u | ((unsigned)args[0].i << 16) | ((unsigned)args[1].i << 8) |
            (unsigned)args[2].i;
    memset(result, 0, sizeof(*result));
    result->i = (int32_t)color;
    fprintf(stderr, "Color.rgb %d,%d,%d -> %#x\n", args[0].i, args[1].i, args[2].i, color);
    return 0;
}

int native_register_widget(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Landroid/widget/Toast;", "makeText", "(Landroid/content/Context;II)Landroid/widget/Toast;",
         native_toast_make_text},
        {"Landroid/widget/Toast;", "makeText",
         "(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;",
         native_toast_make_char_sequence},
        {"Landroid/widget/Toast;", "show", "()V", native_toast_show},
        {"Landroid/graphics/Color;", "argb", "(IIII)I", native_color_argb},
        {"Landroid/graphics/Color;", "rgb", "(III)I", native_color_rgb},
        {"Landroid/view/SurfaceView;", "<init>", "(Landroid/content/Context;)V",
         native_surface_view_init},
        {"Landroid/view/SurfaceView;", "getHolder", "()Landroid/view/SurfaceHolder;",
         native_surface_view_get_holder},
        {"Landroid/view/SurfaceHolder;", "addCallback", "(Landroid/view/SurfaceHolder$Callback;)V",
         native_surface_holder_add_callback},
        {"Landroid/view/SurfaceHolder;", "getSurface", "()Landroid/view/Surface;",
         native_surface_holder_get_surface},
        {"Landroid/view/SurfaceHolder;", "lockCanvas", "()Landroid/graphics/Canvas;",
         native_surface_holder_lock_canvas},
        {"Landroid/view/SurfaceHolder;", "unlockCanvasAndPost", "(Landroid/graphics/Canvas;)V",
         native_surface_holder_unlock_canvas},
        {"Landroid/graphics/Canvas;", "getWidth", "()I", native_canvas_get_width},
        {"Landroid/graphics/Canvas;", "getHeight", "()I", native_canvas_get_height},
        {"Landroid/graphics/Canvas;", "drawRect", "(FFFFLandroid/graphics/Paint;)V",
         native_canvas_draw_rect},
        {"Landroid/graphics/Canvas;", "drawRoundRect",
         "(Landroid/graphics/RectF;FFLandroid/graphics/Paint;)V", native_canvas_draw_round_rect},
        {"Landroid/graphics/Canvas;", "drawLine", "(FFFFLandroid/graphics/Paint;)V",
         native_canvas_draw_line},
        {"Landroid/graphics/Canvas;", "drawText", "(Ljava/lang/String;FFLandroid/graphics/Paint;)V",
         native_canvas_draw_text},
        {"Landroid/view/Surface;", "isValid", "()Z", native_surface_is_valid},
        {"Landroid/view/MotionEvent;", "getX", "()F", native_motion_get_x},
        {"Landroid/view/MotionEvent;", "getY", "()F", native_motion_get_y},
        {"Landroid/view/MotionEvent;", "getAction", "()I", native_motion_get_action},
        {"Landroid/view/View;", "setFocusable", "(Z)V", native_view_set_focusable},
        {"Landroid/view/View;", "getSystemUiVisibility", "()I", native_view_get_system_ui_visibility},
        {"Landroid/view/View;", "setSystemUiVisibility", "(I)V", native_view_set_system_ui_visibility},
        {"Landroid/graphics/Paint;", "<init>", "(I)V", native_paint_init},
        {"Landroid/graphics/Paint;", "setShader", "(Landroid/graphics/Shader;)Landroid/graphics/Shader;",
         native_paint_set_shader},
        {"Landroid/graphics/Paint;", "setTextAlign", "(Landroid/graphics/Paint$Align;)V",
         native_paint_set_text_align},
        {"Landroid/graphics/Paint;", "setStyle", "(Landroid/graphics/Paint$Style;)V",
         native_paint_set_style},
        {"Landroid/graphics/Paint;", "setStrokeWidth", "(F)V", native_paint_set_stroke_width},
        {"Landroid/graphics/Paint;", "setTextSize", "(F)V", native_paint_set_text_size},
        {"Landroid/graphics/Paint;", "setColor", "(I)V", native_paint_set_color},
        {"Landroid/graphics/Paint;", "setAlpha", "(I)V", native_paint_set_alpha},
        {"Landroid/graphics/Paint;", "setTypeface",
         "(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;", native_paint_set_typeface},
        {"Landroid/graphics/Paint;", "measureTextNative", "(Ljava/lang/String;I)F",
         native_paint_measure_text},
        {"Landroid/graphics/Paint;", "measureTextHeightNative", "(Ljava/lang/String;I)F",
         native_paint_measure_text_height},
        {"Landroid/graphics/Paint;", "getFontMetricsNative",
         "(Landroid/graphics/Paint$FontMetrics;)F", native_paint_get_font_metrics},
        {"Landroid/graphics/LinearGradient;", "<init>",
         "(FFFFIILandroid/graphics/Shader$TileMode;)V", native_linear_gradient_init},
        {"Landroid/graphics/RectF;", "<init>", "()V", native_rectf_init},
        {"Landroid/graphics/RectF;", "set", "(FFFF)V", native_rectf_set},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
