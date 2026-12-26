#include "native_internal.h"

int native_register_platform(Runtime *rt)
{
    static const struct NativeBinding rows[] = {
        {"Ljava/lang/System;", "currentTimeMillis", "()J", native_current_time_millis},
        {"Ljava/lang/System;", "nanoTime", "()J", native_nano_time},
        {"Landroid/os/SystemClock;", "uptimeMillis", "()J", native_uptime_millis},
        {"Ljava/lang/Thread;", "start", "()V", native_thread_start},
        {"Ljava/lang/Thread;", "join", "()V", native_thread_join},
        {"Ljava/lang/Thread;", "sleep", "(J)V", native_thread_sleep},
        {"Ljava/lang/Thread;", "currentThread", "()Ljava/lang/Thread;", native_current_thread},
        {"Landroid/util/Log;", "println", "(Ljava/lang/String;Ljava/lang/String;)I",
         native_log_println},
        {"Ljava/lang/Math;", "sin", "(D)D", native_math_sin},
        {"Ljava/lang/Math;", "cos", "(D)D", native_math_cos},
        {"Ljava/lang/Math;", "tan", "(D)D", native_math_tan},
        {"Ljava/lang/Math;", "sqrt", "(D)D", native_math_sqrt},
        {"Ljava/lang/Math;", "log", "(D)D", native_math_log},
        {"Ljava/lang/Math;", "log10", "(D)D", native_math_log10},
        {"Ljava/lang/Math;", "pow", "(DD)D", native_math_pow},
        {"Ljava/lang/Math;", "hypot", "(DD)D", native_math_hypot},
        {"Landroid/widget/Toast;", "show", "()V", native_toast_show},
        {"Landroid/view/SurfaceHolder;", "lockCanvas", "()Landroid/graphics/Canvas;",
         native_surface_holder_lock_canvas},
        {"Landroid/view/SurfaceHolder;", "unlockCanvasAndPost", "(Landroid/graphics/Canvas;)V",
         native_surface_holder_unlock_canvas},
        {"Landroid/graphics/Canvas;", "drawRect", "(FFFFLandroid/graphics/Paint;)V",
         native_canvas_draw_rect},
        {"Landroid/graphics/Canvas;", "drawRoundRect",
         "(Landroid/graphics/RectF;FFLandroid/graphics/Paint;)V", native_canvas_draw_round_rect},
        {"Landroid/graphics/Canvas;", "drawLine", "(FFFFLandroid/graphics/Paint;)V",
         native_canvas_draw_line},
        {"Landroid/graphics/Canvas;", "drawText", "(Ljava/lang/String;FFLandroid/graphics/Paint;)V",
         native_canvas_draw_text},
        {"Landroid/graphics/Paint;", "measureTextNative", "(Ljava/lang/String;I)F",
         native_paint_measure_text},
        {"Landroid/graphics/Paint;", "measureTextHeightNative", "(Ljava/lang/String;I)F",
         native_paint_measure_text_height},
        {"Landroid/graphics/Paint;", "getFontMetricsNative",
         "(Landroid/graphics/Paint$FontMetrics;)F", native_paint_get_font_metrics},
        {"Landroid/view/View;", "invalidate", "()V", native_view_invalidate},
        {"Landroid/view/ViewRootImpl;", "dispatchMirror", "(Landroid/view/View;)V",
         native_view_root_dispatch_mirror},
    };

    return native_bind(rt, rows, sizeof(rows) / sizeof(rows[0]));
}
