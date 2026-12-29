#include <android/native_activity.h>
#include <android/native_window.h>

#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <android/log.h>

#include <stdlib.h>

extern void valia_on_create(void);
extern void valia_on_destroy(void);
extern void valia_render(void);

#define LOG_TAG "Valia"

#define LOGI(...) \
    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

#define LOGE(...) \
    __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

typedef struct {
    EGLDisplay display;
    EGLContext context;
    EGLSurface surface;
} ValiaGraphics;

static ValiaGraphics graphics = {
    EGL_NO_DISPLAY,
    EGL_NO_CONTEXT,
    EGL_NO_SURFACE
};

static void destroy_graphics(void) {
    if (graphics.display == EGL_NO_DISPLAY) {
        return;
    }

    eglMakeCurrent(
        graphics.display,
        EGL_NO_SURFACE,
        EGL_NO_SURFACE,
        EGL_NO_CONTEXT
    );

    LOGI("EGL context initialized");

    LOGI(
        "OpenGL ES version: %s",
        (const char *)glGetString(GL_VERSION)
    );

    if (graphics.surface != EGL_NO_SURFACE) {
        eglDestroySurface(
            graphics.display,
            graphics.surface
        );
    }

    if (graphics.context != EGL_NO_CONTEXT) {
        eglDestroyContext(
            graphics.display,
            graphics.context
        );
    }

    eglTerminate(graphics.display);

    graphics.display = EGL_NO_DISPLAY;
    graphics.context = EGL_NO_CONTEXT;
    graphics.surface = EGL_NO_SURFACE;
}

static void on_window_created(
    ANativeActivity *activity,
    ANativeWindow *window
) {
    LOGI("Native window created");

    LOGI(
        "Window dimensions: %d x %d",
        ANativeWindow_getWidth(window),
        ANativeWindow_getHeight(window)
    );

    (void)activity;

    const EGLint config_attributes[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_NONE
    };

    const EGLint context_attributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    EGLint config_count = 0;
    EGLConfig config;

    graphics.display = eglGetDisplay(
        EGL_DEFAULT_DISPLAY
    );

    if (graphics.display == EGL_NO_DISPLAY) {
        LOGE("eglGetDisplay failed");
        return;
    }

    if (!eglInitialize(
        graphics.display,
        NULL,
        NULL
    )) {
        LOGE("eglInitialize failed");
        goto fail;
    }

    if (!eglChooseConfig(
        graphics.display,
        config_attributes,
        &config,
        1,
        &config_count
    ) || config_count == 0) {
        LOGE("eglChooseConfig failed");
        goto fail;
    }

    EGLint format = 0;

    if (!eglGetConfigAttrib(
        graphics.display,
        config,
        EGL_NATIVE_VISUAL_ID,
        &format
    )) {
        LOGE("eglGetConfigAttrib failed");
        goto fail;
    }

    if (ANativeWindow_setBuffersGeometry(
        window,
        0,
        0,
        format
    ) != 0) {
        LOGE("ANativeWindow_setBuffersGeometry failed");
        goto fail;
    }

    graphics.surface = eglCreateWindowSurface(
        graphics.display,
        config,
        window,
        NULL
    );

    if (graphics.surface == EGL_NO_SURFACE) {
        LOGE("eglCreateWindowSurface failed");
        goto fail;
    }

    graphics.context = eglCreateContext(
        graphics.display,
        config,
        EGL_NO_CONTEXT,
        context_attributes
    );

    if (graphics.context == EGL_NO_CONTEXT) {
        LOGE("eglCreateContext failed");
        goto fail;
    }

    if (!eglMakeCurrent(
        graphics.display,
        graphics.surface,
        graphics.surface,
        graphics.context
    )) {
        LOGE("eglMakeCurrent failed");
        goto fail;
    }

    valia_render();

    EGLint width = 0;
    EGLint height = 0;

    eglQuerySurface(
        graphics.display,
        graphics.surface,
        EGL_WIDTH,
        &width
    );

    eglQuerySurface(
        graphics.display,
        graphics.surface,
        EGL_HEIGHT,
        &height
    );

    LOGI("EGL surface: %d x %d", width, height);

    glViewport(0, 0, width, height);

    if (!eglSwapBuffers(
        graphics.display,
        graphics.surface
    )) {
        LOGE("eglSwapBuffers failed");
    }

    return;

fail:
    destroy_graphics();
}

static void on_window_destroyed(
    ANativeActivity *activity,
    ANativeWindow *window
) {
    (void)activity;
    (void)window;

    destroy_graphics();
}

static void on_activity_destroyed(
    ANativeActivity *activity
) {
    (void)activity;

    destroy_graphics();
    valia_on_destroy();
}

void ANativeActivity_onCreate(
    ANativeActivity *activity,
    void *saved_state,
    size_t saved_state_size
) {
   (void)saved_state;
    (void)saved_state_size;

    LOGI("NativeActivity created");

    activity->callbacks->onNativeWindowCreated = on_window_created;

    activity->callbacks->onNativeWindowDestroyed = on_window_destroyed;

    activity->callbacks->onDestroy = on_activity_destroyed;

    valia_on_create();

    LOGI("Valia initialized");
}