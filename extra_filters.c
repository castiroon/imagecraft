// extra_filters.c
// Доп фильтры 
#include <stdio.h>
#include <stdlib.h>
#include "bmp.h"
#include "extra_filters.h"

int apply_sepia(Image* img, const char** args, int arg_count) {
    (void)args;
    (void)arg_count;

    if (!img || !img->data) return -1; // ошибка

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            int index = (y * img->width + x) * 3;
            uint8_t r = img->data[index + 2]; // R
            uint8_t g = img->data[index + 1]; // G
            uint8_t b = img->data[index + 0]; // B

            int new_r = (int)(0.393 * r + 0.769 * g + 0.189 * b);
            int new_g = (int)(0.349 * r + 0.686 * g + 0.168 * b);
            int new_b = (int)(0.272 * r + 0.534 * g + 0.131 * b);

            img->data[index + 2] = (new_r > 255) ? 255 : new_r;
            img->data[index + 1] = (new_g > 255) ? 255 : new_g;
            img->data[index + 0] = (new_b > 255) ? 255 : new_b;
        }
    }

    return 0; // успех
}

int apply_red_tint(Image* img, const char** args, int arg_count) {
    (void)args;
    (void)arg_count;

    if (!img || !img->data) return -1;

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            int index = (y * img->width + x) * 3;
            uint8_t r = img->data[index + 2]; // R
            uint8_t g = img->data[index + 1]; // G
            uint8_t b = img->data[index + 0]; // B

            int new_r = (int)(r * 1.5);
            int new_g = (int)(g * 0.7);
            int new_b = (int)(b * 0.7);

            img->data[index + 2] = (new_r > 255) ? 255 : new_r;
            img->data[index + 1] = (new_g > 255) ? 255 : new_g;
            img->data[index + 0] = (new_b > 255) ? 255 : new_b;
        }
    }

    return 0;
}