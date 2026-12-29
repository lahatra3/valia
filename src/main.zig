export fn valia_on_create() callconv(.c) void {
    // Initialisation future de l'application.
}

export fn valia_on_destroy() callconv(.c) void {
    // Libération future des ressources.
}

export fn valia_render() callconv(.c) void {
    log("Zig renderer called");

    glClearColor(
        0.0,
        0.2,
        0.8,
        1.0,
    );

    glClear(GL_COLOR_BUFFER_BIT);
}

const GL_COLOR_BUFFER_BIT: u32 = 0x00004000;

extern "GLESv3" fn glClearColor(
    red: f32,
    green: f32,
    blue: f32,
    alpha: f32,
) callconv(.c) void;

extern "GLESv3" fn glClear(
    mask: u32,
) callconv(.c) void;

extern "log" fn __android_log_write(
    priority: c_int,
    tag: [*:0]const u8,
    text: [*:0]const u8,
) callconv(.c) c_int;

const ANDROID_LOG_INFO: c_int = 4;

fn log(message: [*:0]const u8) void {
    _ = __android_log_write(
        ANDROID_LOG_INFO,
        "Valia",
        message,
    );
}
