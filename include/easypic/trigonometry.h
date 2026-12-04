/* Whole-degree trigonometry, scaled by 1000. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_TRIGONOMETRY_H
#define EASYPIC_TRIGONOMETRY_H

/* round(1000 * sin(d * pi / 180)) for d in [0, 90]. XC8 places const data in ROM. */
static const int ep_sine_quadrant[] = {
    0, 17, 35, 52, 70, 87, 105, 122, 139, 156,
    174, 191, 208, 225, 242, 259, 276, 292, 309, 326,
    342, 358, 375, 391, 407, 423, 438, 454, 469, 485,
    500, 515, 530, 545, 559, 574, 588, 602, 616, 629,
    643, 656, 669, 682, 695, 707, 719, 731, 743, 755,
    766, 777, 788, 799, 809, 819, 829, 839, 848, 857,
    866, 875, 883, 891, 899, 906, 914, 921, 927, 934,
    940, 946, 951, 956, 961, 966, 970, 974, 978, 982,
    985, 988, 990, 993, 995, 996, 998, 999, 999, 1000,
    1000
};

static int ep_sine_degrees(unsigned int angle) {
    unsigned char negative = angle >= 180u;
    if (negative) angle -= 180u;
    if (angle > 90u) angle = 180u - angle;
    int magnitude = ep_sine_quadrant[angle];
    return negative ? -magnitude : magnitude;
}

/* XC8 internal call depth: 2 (including the ROM lookup). */
static int sinE3(unsigned int angle) {
    return ep_sine_degrees(angle % 360u);
}

/* Reduce before applying the phase shift so the largest PIC word works. */
/* XC8 internal call depth: 2 (including the ROM lookup). */
static int cosE3(unsigned int angle) {
    angle %= 360u;
    return ep_sine_degrees(angle >= 270u ? angle - 270u : angle + 90u);
}
#endif
