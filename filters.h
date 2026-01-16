// filters.h

#ifndef FILTERS_H
#define FILTERS_H

#include "bmp.h"  // для Image

// Структура фильтра
typedef struct {
    const char* name;           // имя фильтра (например, "gs", "crop")
    int (*apply)(Image* img, const char** args, int arg_count); // функция применения
} Filter;

// Внешнее объявление массива фильтров и его размера
extern Filter filters[];
extern int filter_count;

// Функция, применяющая список фильтров к изображению
int apply_filters(Image* img, int argc, char** argv);

#endif // FILTERS_H