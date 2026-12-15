// Diagnostic title only: verifies XSDK startup, GPU initialization, display setup,
// frame presentation, controller input, and a read-back check of the cleared frame.
// This is not the Web Dashers game port.

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"
#include "xsdk/texture.h"

enum {
    SPLASH_MS = 1500,
    BUFFERS = 2,
    SWAP_INTERVAL = 1,
    BEGIN_TIMEOUT_MS = 5000,
    FENCE_TIMEOUT_MS = 1000,
    CLEAR_ARGB = 0xFF183060,
    MAX_WIDTH = 1280,
};

static uint32_t passed_count;
static uint32_t failed_count;

static void check(const char *name, bool passed)
{
    xsdk_log_write("%s: %s", passed ? "PASS" : "FAIL", name);
    passed_count += passed;
    failed_count += !passed;
}

static uint32_t frame_pixel(uint32_t address, uint32_t width, uint32_t y)
{
    XsdkTexture frame;
    if (width > MAX_WIDTH ||
        !NT_SUCCESS(xsdk_texture_init(&frame, XSDK_FORMAT_A8R8G8B8, width, 720, 1, true))) {
        return 0;
    }
    xsdk_texture_attach(&frame, xsdk_present_pixels(address));
    static uint32_t row[MAX_WIDTH];
    xsdk_texture_download_rows(&frame, 0, y, 1, row, sizeof row);
    return __builtin_bswap32(row[width / 2]);
}

int main(void)
{
    xsdk_log_write("Web Dashers 360 diagnostic title; press Back to exit");
    NTSTATUS status = xsdk_splash_show(SPLASH_MS);
    if (!NT_SUCCESS(status))
        xsdk_log_write("splash failed: 0x%08X", (unsigned)status);

    status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("xsdk_gpu_open failed: 0x%08X", (unsigned)status);
        return 1;
    }

    uint32_t width = 0;
    uint32_t height = 0;
    status = xsdk_present_open(XSDK_DISPLAY_720P, BUFFERS, SWAP_INTERVAL, &width, &height);
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("xsdk_present_open failed: 0x%08X", (unsigned)status);
        (void)xsdk_gpu_close();
        return 1;
    }

    xsdk_log_write("display: %ux%u", (unsigned)width, (unsigned)height);
    bool first_frame_checked = false;

    for (;;) {
        INPUT_STATE input = {0};
        if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS &&
            (input.gamepad.buttons & INPUT_GAMEPAD_BACK))
            break;

        uint32_t address = 0;
        status = xsdk_present_begin(&address, BEGIN_TIMEOUT_MS);
        if (!NT_SUCCESS(status)) {
            xsdk_log_write("xsdk_present_begin failed: 0x%08X", (unsigned)status);
            failed_count++;
            break;
        }

        xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);

        if (!first_frame_checked) {
            status = xsdk_gpu_wait(xsdk_gpu_fence(), FENCE_TIMEOUT_MS);
            const uint32_t pixel = NT_SUCCESS(status)
                ? frame_pixel(address, width, height / 2)
                : 0;
            check("resolved frame center matches clear color",
                  NT_SUCCESS(status) && pixel == CLEAR_ARGB);
            first_frame_checked = true;
        }

        xsdk_present_end();
    }

    xsdk_present_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("xsdk_gpu_close failed: 0x%08X", (unsigned)status);

    xsdk_log_write("checks: %u passed, %u failed",
                   (unsigned)passed_count, (unsigned)failed_count);
    xsdk_log_write("diagnostic title ended");
    return failed_count == 0 ? 0 : 2;
}
