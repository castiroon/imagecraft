// filters.c

#include "extra_filters.h" 
#include "filters.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Вспомогательная функция: clamp значение в [0, 255]
static inline unsigned char clamp(int val) {
    if (val < 0) return 0;
    if (val > 255) return 255;
    return (unsigned char)val;
}

// Вспомогательная функция для qsort 
int compare_int(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

// 1. Grayscale (-gs)
int grayscale_filter(Image* img, const char** args, int count) {
    (void)args;
    (void)count;

    for (int i = 0; i < img->width * img->height; i++) {
        uint8_t* pixel = &img->data[i * 3];
        float r = pixel[0] / 255.0f;  // B
        float g = pixel[1] / 255.0f;  // G
        float b = pixel[2] / 255.0f;  // R
        // Формула: Y = 0.299*R + 0.587*G + 0.114*B
        // Но у нас BGR → R = pixel[2], G = pixel[1], B = pixel[0]
        float gray = 0.299f * b + 0.587f * g + 0.114f * r;
        unsigned char val = clamp((int)(gray * 255.0f));
        pixel[0] = pixel[1] = pixel[2] = val;
    }
    return 0;
}

// 2. Negative (-neg)
int negative_filter(Image* img, const char** args, int count) {
    (void)args;
    (void)count;

    for (int i = 0; i < img->width * img->height * 3; i++) {
        img->data[i] = 255 - img->data[i];
    }
    return 0;
}

// 3. Crop (-crop width height)
int crop_filter(Image* img, const char** args, int count) {
    if (count < 2) {
        fprintf(stderr, "Error: -crop requires width and height\n");
        return -1;
    }

    int w = atoi(args[0]);
    int h = atoi(args[1]);

    if (w <= 0 || h <= 0) {
        fprintf(stderr, "Error: Invalid crop dimensions\n");
        return -1;
    }

    // Ограничиваем размеры до текущих
    w = (w > img->width) ? img->width : w;
    h = (h > img->height) ? img->height : h;

    int new_size = w * h * 3;
    uint8_t* new_data = (uint8_t*)malloc(new_size);
    if (!new_data) {
        fprintf(stderr, "Error: Memory allocation failed for cropped image\n");
        return -1;
    }

    // Копируем верхний левый угол
    for (int y = 0; y < h; y++) {
        memcpy(new_data + y * w * 3,
               img->data + y * img->width * 3,
               w * 3);
    }

    free(img->data);
    img->data = new_data;
    img->width = w;
    img->height = h;

    return 0;
}

// 4. Sharpening (-sharp)
int sharpen_filter(Image* img, const char** args, int count) {
    (void)args;
    (void)count;

    int kernel[3][3] = {
    {-1, -1, -1},
    {-1,  8, -1},  
    {-1, -1, -1}
};
    int ksize = 3;
    int half = ksize / 2;

    // Создаём временный буфер
    uint8_t* temp = (uint8_t*)malloc(img->width * img->height * 3);
    if (!temp) {
        fprintf(stderr, "Error: Memory allocation failed for temp buffer\n");
        return -1;
    }
    memcpy(temp, img->data, img->width * img->height * 3);

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            float sum_r = 0, sum_g = 0, sum_b = 0;
            for (int ky = 0; ky < ksize; ky++) {
                for (int kx = 0; kx < ksize; kx++) {
                    int px = x + kx - half;
                    int py = y + ky - half;
                    // Граничное условие: ближайший пиксель
                    if (px < 0) px = 0;
                    if (px >= img->width) px = img->width - 1;
                    if (py < 0) py = 0;
                    if (py >= img->height) py = img->height - 1;

                    int idx = (py * img->width + px) * 3;
                    sum_r += kernel[ky][kx] * temp[idx + 0]; // B
                    sum_g += kernel[ky][kx] * temp[idx + 1]; // G
                    sum_b += kernel[ky][kx] * temp[idx + 2]; // R
                }
            }

            // ДОБАВЛЯЕМ ИСХОДНЫЙ ПИКСЕЛЬ ОБРАТНО!
            int idx = (y * img->width + x) * 3;
            sum_r += temp[idx + 0]; // B
            sum_g += temp[idx + 1]; // G
            sum_b += temp[idx + 2]; // R

            // Применяем clamp
            img->data[idx + 0] = clamp((int)roundf(sum_r)); // B
            img->data[idx + 1] = clamp((int)roundf(sum_g)); // G
            img->data[idx + 2] = clamp((int)roundf(sum_b)); // R
        }
    }

    free(temp);
    return 0;
}

// 5. Edge Detection (-edge threshold)
int edge_filter(Image* img, const char** args, int count) {
    if (count < 1) {
        fprintf(stderr, "Error: -edge requires threshold\n");
        return -1;
    }

    float threshold = atof(args[0]);
    if (threshold < 0.0f || threshold > 1.0f) {
        fprintf(stderr, "Error: Threshold must be in [0, 1]\n");
        return -1;
    }

    // Сначала делаем градации серого
    grayscale_filter(img, NULL, 0);

    int kernel[3][3] = {
        {-1, -1, -1},
        {-1,  7, -1},
        {-1, -1, -1}
    };
    int ksize = 3;
    int half = ksize / 2;

    uint8_t* temp = (uint8_t*)malloc(img->width * img->height);
    if (!temp) {
        fprintf(stderr, "Error: Memory allocation failed for temp buffer\n");
        return -1;
    }
    for (int i = 0; i < img->width * img->height; i++) {
        temp[i] = img->data[i * 3]; 
    }

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            float sum = 0; 
            for (int ky = 0; ky < ksize; ky++) {
                for (int kx = 0; kx < ksize; kx++) {
                    int px = x + kx - half;
                    int py = y + ky - half;
                    if (px < 0) px = 0;
                    if (px >= img->width) px = img->width - 1;
                    if (py < 0) py = 0;
                    if (py >= img->height) py = img->height - 1;

                    int idx = py * img->width + px;
                    sum += kernel[ky][kx] * temp[idx];
                }
            }

            int val = (int)sum;
            if (val < 0) val = 0;
            if (val > 255) val = 255;

            int idx = (y * img->width + x) * 3;
            if (val > threshold * 255.0f) {
                img->data[idx + 0] = img->data[idx + 1] = img->data[idx + 2] = 255;
            } else {
                img->data[idx + 0] = img->data[idx + 1] = img->data[idx + 2] = 0;
            }
        }
    }

    free(temp);
    return 0;
}


// 6. Median Filter (-med window) 
int median_filter(Image* img, const char** args, int count) {
    if (count < 1) {
        fprintf(stderr, "Error: -med requires window size\n");
        return -1;
    }

    int window = atoi(args[0]);
    if (window % 2 == 0) window++;
    if (window < 1) window = 1;

    int half = window / 2;
    uint8_t* temp = (uint8_t*)malloc(img->width * img->height * 3);
    if (!temp) {
        fprintf(stderr, "Error: Memory allocation failed for temp buffer\n");
        return -1;
    }
    memcpy(temp, img->data, img->width * img->height * 3);

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            int r_vals[window * window], g_vals[window * window], b_vals[window * window];
            int cnt = 0;

            for (int dy = -half; dy <= half; dy++) {
                for (int dx = -half; dx <= half; dx++) {
                    int px = x + dx;
                    int py = y + dy;
                    if (px < 0) px = 0;
                    if (px >= img->width) px = img->width - 1;
                    if (py < 0) py = 0;
                    if (py >= img->height) py = img->height - 1;

                    int idx = (py * img->width + px) * 3;
                    r_vals[cnt] = temp[idx + 0]; // B
                    g_vals[cnt] = temp[idx + 1]; // G
                    b_vals[cnt] = temp[idx + 2]; // R
                    cnt++;
                }
            }

            // Сортируем каждый канал отдельно
            qsort(r_vals, cnt, sizeof(int), compare_int);
            qsort(g_vals, cnt, sizeof(int), compare_int);
            qsort(b_vals, cnt, sizeof(int), compare_int);

            int med_idx = cnt / 2;
            int r_med = r_vals[med_idx];
            int g_med = g_vals[med_idx];
            int b_med = b_vals[med_idx];

            int idx = (y * img->width + x) * 3;
            img->data[idx + 0] = clamp(r_med); // B
            img->data[idx + 1] = clamp(g_med); // G
            img->data[idx + 2] = clamp(b_med); // R
        }
    }

    free(temp);
    return 0;
}

// 7. Gaussian Blur (-blur sigma) 
int blur_filter(Image* img, const char** args, int count) {
    if (count < 1) {
        fprintf(stderr, "Error: -blur requires sigma\n");
        return -1;
    }

    float sigma = atof(args[0]);
    if (sigma <= 0.0f) {
        fprintf(stderr, "Error: Sigma must be positive\n");
        return -1;
    }

    int ksize = (int)(6 * sigma + 1);
    if (ksize % 2 == 0) ksize++; 
    if (ksize < 3) ksize = 3;

    int half = ksize / 2;

    // Выделяем память под ядро и временный буфер
    float* kernel = (float*)malloc(ksize * ksize * sizeof(float));
    uint8_t* temp = (uint8_t*)malloc(img->width * img->height * 3);
    if (!kernel || !temp) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        free(kernel);
        free(temp);
        return -1;
    }
    memcpy(temp, img->data, img->width * img->height * 3);

    // вычисляем Гауссово ядро
    float norm = 0.0f;
    for (int ky = 0; ky < ksize; ky++) {
        for (int kx = 0; kx < ksize; kx++) {
            float dx = (float)(kx - half);
            float dy = (float)(ky - half);
            float dist_sq = dx * dx + dy * dy;
            float weight = expf(-dist_sq / (2.0f * sigma * sigma));
            kernel[ky * ksize + kx] = weight;
            norm += weight;
        }
    }

    // Нормализуем ядро (сумма = 1)
    for (int i = 0; i < ksize * ksize; i++) {
        kernel[i] /= norm;
    }

    // применяем свёртку
    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            float sum_r = 0.0f, sum_g = 0.0f, sum_b = 0.0f;

            for (int ky = 0; ky < ksize; ky++) {
                for (int kx = 0; kx < ksize; kx++) {
                    int px = x + kx - half;
                    int py = y + ky - half;

                    // Граничное условие: ближайший пиксель
                    if (px < 0) px = 0;
                    if (px >= img->width) px = img->width - 1;
                    if (py < 0) py = 0;
                    if (py >= img->height) py = img->height - 1;

                    int idx = (py * img->width + px) * 3;
                    float weight = kernel[ky * ksize + kx];
                    sum_r += weight * temp[idx + 0]; // B
                    sum_g += weight * temp[idx + 1]; // G
                    sum_b += weight * temp[idx + 2]; // R
                }
            }

            int idx = (y * img->width + x) * 3;
            img->data[idx + 0] = clamp((int)(sum_r + 0.5f)); // B
            img->data[idx + 1] = clamp((int)(sum_g + 0.5f)); // G
            img->data[idx + 2] = clamp((int)(sum_b + 0.5f)); // R
        }
    }

    free(kernel);
    free(temp);
    return 0;
}

// Массив всех фильтров
Filter filters[] = {
    {"crop", crop_filter},
    {"gs", grayscale_filter},
    {"neg", negative_filter},
    {"sharp", sharpen_filter},
    {"edge", edge_filter},
    {"med", median_filter},
    {"blur", blur_filter},
    { "sepia", apply_sepia }, // Доп фильтр
    { "redtint", apply_red_tint } // Доп фильтр
};

int filter_count = sizeof(filters) / sizeof(filters[0]);

// Функция, применяющая список фильтров
int apply_filters(Image* img, int argc, char** argv) {
    int i = 0;
    while (i < argc) {
        if (argv[i][0] != '-') {
            fprintf(stderr, "Error: Expected filter name starting with '-', got '%s'\n", argv[i]);
            return -1;
        }

        const char* filter_name = argv[i] + 1; // пропускаем '-'
        int j;
        Filter* f = NULL;
        for (j = 0; j < filter_count; j++) {
            if (strcmp(filter_name, filters[j].name) == 0) {
                f = &filters[j];
                break;
            }
        }

        if (!f) {
            fprintf(stderr, "Error: Unknown filter '%s'\n", filter_name);
            return -1;
        }

        // Подсчитываем параметры
        int param_count = 0;
        int k = i + 1;
        while (k < argc && argv[k][0] != '-') {
            param_count++;
            k++;
        }

        int result = f->apply(img, (const char**)&argv[i + 1], param_count);
        if (result != 0) {
            fprintf(stderr, "Error: Failed to apply filter '%s'\n", filter_name);
            return -1;
        }

        i = k; // переходим к следующему фильтру
    }

    return 0;
} 