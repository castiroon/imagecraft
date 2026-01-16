// bmp.c

#include "bmp.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// Вспомогательная функция: вычисляет padding для строки
static int calculate_padding(int width) {
    return (4 - (width * 3) % 4) % 4;
}

Image* load_bmp(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file '%s' (%s)\n", filename, strerror(errno));
        return NULL;
    }

    // Читаем BITMAPFILEHEADER
    uint8_t file_header[14];
    if (fread(file_header, 1, 14, file) != 14) {
        fprintf(stderr, "Error: Failed to read BMP file header\n");
        fclose(file);
        return NULL;
    }

    // Проверяем сигнатуру "BM"
    if (file_header[0] != 'B' || file_header[1] != 'M') {
        fprintf(stderr, "Error: Not a valid BMP file\n");
        fclose(file);
        return NULL;
    }

    // Читаем BITMAPINFOHEADER (40 байт)
    uint8_t info_header[40];
    if (fread(info_header, 1, 40, file) != 40) {
        fprintf(stderr, "Error: Failed to read BMP info header\n");
        fclose(file);
        return NULL;
    }

    // Извлекаем параметры
    int width = *(int*)(info_header + 4);
    int height = *(int*)(info_header + 8);
    int bit_count = *(short*)(info_header + 14);
    int compression = *(int*)(info_header + 16);

    // Проверяем: 24 бита, без сжатия
    if (bit_count != 24 || compression != 0) {
        fprintf(stderr, "Error: Only 24-bit uncompressed BMP is supported\n");
        fclose(file);
        return NULL;
    }

    // Вычисляем offset до данных
    int data_offset = *(int*)(file_header + 10);

    // Переходим к данным
    if (fseek(file, data_offset, SEEK_SET) != 0) {
        fprintf(stderr, "Error: Failed to seek to image data\n");
        fclose(file);
        return NULL;
    }

    // Создаём структуру Image
    Image* img = (Image*)malloc(sizeof(Image));
    if (!img) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(file);
        return NULL;
    }

    img->width = width;
    img->height = height;
    int row_size = width * 3; // 3 байта на пиксель
    int padding = calculate_padding(width);

    // Выделяем память под данные (без padding'а)
    img->data = (uint8_t*)malloc(row_size * height);
    if (!img->data) {
        fprintf(stderr, "Error: Memory allocation failed for image data\n");
        free(img);
        fclose(file);
        return NULL;
    }

    // Читаем строки снизу вверх — мы перевернём их при чтении
    uint8_t* buffer = (uint8_t*)malloc(row_size + padding);
    if (!buffer) {
        fprintf(stderr, "Error: Memory allocation failed for row buffer\n");
        free(img->data);
        free(img);
        fclose(file);
        return NULL;
    }

    // Читаем строки снизу вверх — записываем в наш массив сверху вниз
    for (int y = height - 1; y >= 0; y--) {
        if (fread(buffer, 1, row_size + padding, file) != (size_t)(row_size + padding)) {
            fprintf(stderr, "Error: Failed to read row %d\n", y);
            free(buffer);
            free(img->data);
            free(img);
            fclose(file);
            return NULL;
        }
        memcpy(img->data + y * row_size, buffer, row_size);
    }

    free(buffer);
    fclose(file);
    return img;
}

int save_bmp(const char* filename, const Image* img) {
    if (!img || !filename) return -1;

    FILE* file = fopen(filename, "wb");
    if (!file) {
        fprintf(stderr, "Error: Cannot create file '%s' (%s)\n", filename, strerror(errno));
        return -1;
    }

    int width = img->width;
    int height = img->height;
    int row_size = width * 3;
    int padding = calculate_padding(width);
    int total_size = 54 + (row_size + padding) * height; // 54 = размер заголовков

    // BITMAPFILEHEADER (14 байт)
    uint8_t file_header[14] = {
        'B', 'M',                 // сигнатура
        0, 0, 0, 0,               // размер файла (заполним позже)
        0, 0,                     // зарезервировано
        0, 0,                     // зарезервировано
        54, 0, 0, 0               // смещение до данных
    };

    // BITMAPINFOHEADER (40 байт)
    uint8_t info_header[40] = {
        40, 0, 0, 0,              // размер заголовка
        0, 0, 0, 0,               // ширина (заполним ниже)
        0, 0, 0, 0,               // высота
        1, 0,                     // количество плоскостей
        24, 0,                    // бит на пиксель
        0, 0, 0, 0,               // компрессия (0 = нет)
        0, 0, 0, 0,               // размер изображения (можно 0)
        0, 0, 0, 0,               // горизонтальное разрешение
        0, 0, 0, 0,               // вертикальное разрешение
        0, 0, 0, 0,               // количество цветов в палитре
        0, 0, 0, 0                // количество важных цветов
    };

    // Заполняем ширину и высоту
    memcpy(info_header + 4, &width, 4);
    memcpy(info_header + 8, &height, 4);

    // Заполняем размер файла
    memcpy(file_header + 2, &total_size, 4);

    // Записываем заголовки
    fwrite(file_header, 1, 14, file);
    fwrite(info_header, 1, 40, file);

    // Буфер для строки с padding'ом
    uint8_t* buffer = (uint8_t*)malloc(row_size + padding);
    if (!buffer) {
        fprintf(stderr, "Error: Memory allocation failed for row buffer\n");
        fclose(file);
        return -1;
    }

    // Записываем строки снизу вверх (BMP требует так)
    for (int y = height - 1; y >= 0; y--) {
        memcpy(buffer, img->data + y * row_size, row_size);
        memset(buffer + row_size, 0, padding); // заполняем padding нулями
        fwrite(buffer, 1, row_size + padding, file);
    }

    free(buffer);
    fclose(file);
    return 0;
}

void free_image(Image* img) {
    if (img) {
        if (img->data) free(img->data);
        free(img);
    }
}