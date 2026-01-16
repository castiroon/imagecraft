// extra_filters.h
// Доп фильтры
#ifndef EXTRA_FILTERS_H
#define EXTRA_FILTERS_H

#include "bmp.h"

int apply_sepia(Image* img, const char** args, int arg_count);
int apply_red_tint(Image* img, const char** args, int arg_count);

#endif