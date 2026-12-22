#ifndef TOH_IMAGE_H
#define TOH_IMAGE_H

#include "util.h"

/* Tightly packed 8-bit RGBA image. */
typedef struct {
    int w, h;
    uint8_t *px;
} Image;

bool image_load_png(const char *path, Image *out);
void image_free(Image *img);

/* Port of Calc.cutCirce: keeps a circle of the top-left min(w,h) square. */
Image image_cut_circle(const Image *src);
/* A copy that fits into max x max pixels (box filter); smaller images are copied unchanged. */
Image image_scale_to_fit(const Image *src, int max);
/* Character and wall pictures are kept at most this big: at the closest zoom the biggest token is about 800 px. */
#define TOKEN_IMAGE_MAX 1024
/* Shrinks img in place to fit into max x max pixels; smaller images are left alone. */
void image_shrink(Image *img, int max);
/* Port of Calc.cutHex: keeps a hexagon sized by the image height. */
Image image_cut_hex(const Image *src, bool flat);

#endif
