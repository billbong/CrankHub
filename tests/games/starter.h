#ifndef TEST_STARTER_H
#define TEST_STARTER_H
#include "ink.h"
#include <stdio.h>

static int starter_pressed(int step) {
    return step==1 || step==3;
}

// Check both ends of the track, including the cleared previous position.
static int starter_pixels(const uint8_t *pixels,int step) {
    int right=step==1 || step==2;
    for (int side=0;side<2;side++) {
        int left=88+200*side;
        for (int y=108;y<132;y++) for (int x=left;x<left+24;x++) {
            if (y==120) continue; // The track itself stays lit.
            int lit=!!(pixels[y*STRIDE+x/8] & (128>>(x%8)));
            if (lit!=(side==right)) {
                fprintf(stderr,"Starter step %d: unexpected pixel at %d,%d\n",step,x,y);
                return 0;
            }
        }
    }
    return 1;
}
#endif
