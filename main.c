// main.c

#include <stdio.h>
#include <stdlib.h>
#include "bmp.h"
#include "filters.h"

void print_usage(const char* program_name) {
    fprintf(stderr, "Usage: %s input.bmp output.bmp [filters...]\n", program_name);
    fprintf(stderr, "\nAvailable filters:\n");
    fprintf(stderr, "  -crop width height\n");
    fprintf(stderr, "  -gs\n");
    fprintf(stderr, "  -neg\n");
    fprintf(stderr, "  -sharp\n");
    fprintf(stderr, "  -edge threshold (0.0 to 1.0)\n");
    fprintf(stderr, "  -med window_size\n");
    fprintf(stderr, "  -blur sigma (>0)\n");
    fprintf(stderr, "  -sepia\n"); // Доп фильтр
    fprintf(stderr, "  -redtint\n"); // Доп фильтр
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    const char* input_file = argv[1];
    const char* output_file = argv[2];

    // Загружаем изображение
    Image* img = load_bmp(input_file);
    if (!img) {
        fprintf(stderr, "Failed to load image from '%s'\n", input_file);
        return 1;
    }

    // Применяем фильтры 
    int filter_argc = argc - 3;
    char** filter_argv = (filter_argc > 0) ? &argv[3] : NULL;

    if (filter_argc > 0) {
        if (apply_filters(img, filter_argc, filter_argv) != 0) {
            fprintf(stderr, "Filter pipeline failed\n");
            free_image(img);
            return 1;
        }
    }

    // Сохраняем результат
    if (save_bmp(output_file, img) != 0) {
        fprintf(stderr, "Failed to save image to '%s'\n", output_file);
        free_image(img);
        return 1;
    }

    printf("Image processed successfully: %s -> %s\n", input_file, output_file);

    free_image(img);
    return 0;
}