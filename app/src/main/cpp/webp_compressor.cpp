#include "webp_compressor.h"
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <android/log.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "webp/encode.h"

#define LOG_TAG "AnvilNative"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

struct ProgressUserData {
    ProgressCallback callback;
    void* jni_context;
};

int webp_progress_hook(int percent, const WebPPicture* picture) {
    auto* data = static_cast<ProgressUserData*>(picture->user_data);
    if (data && data->callback) {
        data->callback(percent, data->jni_context);
    }
    return 1; // 1 to continue, 0 to abort
}

int custom_webp_writer(const uint8_t* data, size_t data_size, const WebPPicture* picture) {
    FILE* out = static_cast<FILE*>(picture->custom_ptr);
    if (!out) return 0;
    return fwrite(data, 1, data_size, out) == data_size ? 1 : 0;
}

bool compress_image_fd(int input_fd, int output_fd, int quality, bool lossless, ProgressCallback callback, void* user_data) {
    // Duplicate FDs to safely manage streams without closing JVM descriptors
    int dup_in = dup(input_fd);
    int dup_out = dup(output_fd);

    if (dup_in < 0 || dup_out < 0) {
        LOGE("Failed to duplicate FDs");
        if (dup_in >= 0) close(dup_in);
        if (dup_out >= 0) close(dup_out);
        return false;
    }

    FILE* in_file = fdopen(dup_in, "rb");
    FILE* out_file = fdopen(dup_out, "wb");

    if (!in_file || !out_file) {
        LOGE("Failed to open FILE streams from FDs");
        if (in_file) fclose(in_file);
        else if (dup_in >= 0) close(dup_in);
        
        if (out_file) fclose(out_file);
        else if (dup_out >= 0) close(dup_out);
        return false;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    
    // stb_image decodes raw RGBA pixels (forces 4 channels)
    unsigned char* rgb_data = stbi_load_from_file(in_file, &width, &height, &channels, 4);
    fclose(in_file);

    if (!rgb_data) {
        LOGE("stbi_load_from_file failed to decode image");
        fclose(out_file);
        return false;
    }

    WebPConfig config;
    WebPPicture pic;

    if (!WebPConfigInit(&config) || !WebPPictureInit(&pic)) {
        stbi_image_free(rgb_data);
        fclose(out_file);
        return false;
    }

    config.quality = static_cast<float>(quality);
    config.lossless = lossless ? 1 : 0;
    config.method = 4; // Balance of speed and compression ratio

    pic.width = width;
    pic.height = height;
    pic.use_argb = 1;

    if (!WebPPictureImportRGBA(&pic, rgb_data, width * 4)) {
        stbi_image_free(rgb_data);
        WebPPictureFree(&pic);
        fclose(out_file);
        return false;
    }

    // Reclaim memory immediately after picture import
    stbi_image_free(rgb_data);

    pic.writer = custom_webp_writer;
    pic.custom_ptr = out_file;

    ProgressUserData progress_data = { callback, user_data };
    pic.user_data = &progress_data;
    pic.progress_hook = webp_progress_hook;

    bool success = WebPEncode(&config, &pic);
    if (!success) {
        LOGE("WebPEncode compression failed");
    }

    WebPPictureFree(&pic);
    fclose(out_file);

    return success;
}
