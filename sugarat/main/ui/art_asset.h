#pragma once

#if !defined(ESP_PLATFORM)
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static inline bool ui_read_art(const char *path, uint8_t *data, size_t size)
{
    FILE *file = fopen(path, "rb");
    if (!file) return false;
    const bool complete = fread(data, 1, size, file) == size && fgetc(file) == EOF;
    fclose(file);
    return complete;
}
#endif
