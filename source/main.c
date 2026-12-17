#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FRAME_COUNT 30
#define W 256
#define H 192
#define STRIDE ((W + 7) / 8)
#define FRAME_BYTES (STRIDE * H)

static unsigned char frames[FRAME_COUNT][FRAME_BYTES];
static int currentFrame = 0;
static int eraser = 0;
static int playing = 0;
static int playCounter = 0;

static inline int inside(int x, int y) {
    return x >= 0 && x < W && y >= 0 && y < H;
}

static void putPixel(int frame, int x, int y, int value) {
    if (!inside(x, y)) return;
    unsigned char mask = (unsigned char)(1u << (x & 7));
    unsigned char *p = &frames[frame][y * STRIDE + (x >> 3)];
    if (value) *p |= mask;
    else *p &= (unsigned char)~mask;
}

static int getPixel(int frame, int x, int y) {
    if (!inside(x, y)) return 0;
    return (frames[frame][y * STRIDE + (x >> 3)] >> (x & 7)) & 1;
}

static void drawLine(int frame, int x0, int y0, int x1, int y1, int value) {
    int dx = x1 - x0, dy = y1 - y0;
    int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    if (steps == 0) {
        putPixel(frame, x0, y0, value);
        return;
    }
    for (int i = 0; i <= steps; i++) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        putPixel(frame, x, y, value);
    }
}

static void clearFrame(int frame) {
    memset(frames[frame], 0, FRAME_BYTES);
}

static void copyPrevious(void) {
    if (currentFrame > 0)
        memcpy(frames[currentFrame], frames[currentFrame - 1], FRAME_BYTES);
}

static void renderCanvas(void) {
    u16 *screen = (u16 *)bgGetGfxPtr(3);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            screen[y * W + x] = getPixel(currentFrame, x, y) ? RGB15(0,0,0) : RGB15(31,31,31);
        }
    }
}

static void drawTopInfo(void) {
    consoleClear();
    iprintf(" FLIPNOTE DS LITE\n");
    iprintf("------------------------\n");
    iprintf(" QUADRO: %02d / %02d\n", currentFrame + 1, FRAME_COUNT);
    iprintf(" BORRACHA: %s\n", eraser ? "LIGADA" : "DESLIGADA");
    iprintf(" MODO: %s\n", playing ? "REPRODUCAO" : "DESENHO");
    iprintf("------------------------\n");
    iprintf(" CONTROLES\n\n");
    iprintf(" CANETA: desenhar\n");
    iprintf(" X: borracha\n");
    iprintf(" A: reproduzir/parar\n");
    iprintf(" ESQ/DIR: trocar quadro\n");
    iprintf(" B: limpar quadro\n");
    iprintf(" Y: copiar quadro anterior\n");
    iprintf("------------------------\n");
    iprintf(" Protótipo 0.1\n");
}

int main(void) {
    videoSetMode(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    consoleDemoInit();

    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    (void)bg;

    touchPosition touch;
    int wasTouching = 0;
    int lastX = 0, lastY = 0;

    drawTopInfo();
    renderCanvas();

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        int down = keysDown();
        int held = keysHeld();

        if (down & KEY_A) {
            playing = !playing;
            playCounter = 0;
            drawTopInfo();
        }
        if (!playing) {
            if (down & KEY_X) {
                eraser = !eraser;
                drawTopInfo();
            }
            if (down & KEY_LEFT) {
                if (currentFrame > 0) currentFrame--;
                drawTopInfo();
                renderCanvas();
            }
            if (down & KEY_RIGHT) {
                if (currentFrame < FRAME_COUNT - 1) currentFrame++;
                drawTopInfo();
                renderCanvas();
            }
            if (down & KEY_B) {
                clearFrame(currentFrame);
                renderCanvas();
            }
            if (down & KEY_Y) {
                copyPrevious();
                renderCanvas();
            }

            touchRead(&touch);
            if (held & KEY_TOUCH) {
                int x = touch.px;
                int y = touch.py;
                if (inside(x, y)) {
                    if (wasTouching)
                        drawLine(currentFrame, lastX, lastY, x, y, !eraser);
                    else
                        putPixel(currentFrame, x, y, !eraser);
                    lastX = x;
                    lastY = y;
                    wasTouching = 1;
                    renderCanvas();
                }
            } else {
                wasTouching = 0;
            }
        } else {
            playCounter++;
            if (playCounter >= 7) {
                playCounter = 0;
                currentFrame = (currentFrame + 1) % FRAME_COUNT;
                drawTopInfo();
                renderCanvas();
            }
        }
    }
    return 0;
}
