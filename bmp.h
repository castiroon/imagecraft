// bmp.h

#ifndef BMP_H
#define BMP_H

#include <stdio.h>
#include <stdint.h>

// Структура пикселя (необязательна, но может помочь)
typedef struct {
    uint8_t b;
    uint8_t g;
    uint8_t r;
} Pixel;

// Основная структура изображения
typedef struct {
    int width;
    int height;
    uint8_t* data; // данные в формате BGR, построчно, без padding (мы его уберём при загрузке)
} Image;

// Загружает 24-битное BMP-изображение без сжатия
Image* load_bmp(const char* filename);

// Сохраняет изображение как 24-битное BMP без сжатия
int save_bmp(const char* filename, const Image* img);

// Освобождает память, выделенную под изображение
void free_image(Image* img);

#endif // BMP_H