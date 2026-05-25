#ifndef WEBP_COMPRESSOR_H
#define WEBP_COMPRESSOR_H

typedef void (*ProgressCallback)(int percentage, void* user_data);

// Core compression: Decodes input_fd using stb_image and encodes to output_fd using libwebp
bool compress_image_fd(
    int input_fd, 
    int output_fd, 
    int quality, 
    bool lossless, 
    ProgressCallback callback, 
    void* user_data
);

#endif // WEBP_COMPRESSOR_H
