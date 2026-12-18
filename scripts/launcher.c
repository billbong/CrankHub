// Feed packed monochrome scanlines to the build-time PNG writer.
#include "arcade.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc,char **argv) {
    if (argc!=2) return 1;
    static uint8_t pixels[PIXELS_BYTES];
    int width=atoi(argv[1]);
    int height=width==32 ? 32 : width==350 ? 155 : 240;
    if (width!=32 && width!=350 && width!=400) return 1;
    launcher_art(pixels,width);
    for (int y=0;y<height;y++) {
        size_t bytes=(width+7)/8;
        if (fwrite(pixels+y*STRIDE,1,bytes,stdout)!=bytes) return 1;
    }
    return 0;
}
