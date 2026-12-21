#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define WIDTH 1920
#define HEIGHT 1080

#define MAX_ITER 2048

void save_bmp32(const char *filename, const uint32_t *pixels, int width, int height) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        printf("Failed to open file: %s\n", filename);
        return;
    }
    
    uint32_t image_size = width * height * 4;
    uint32_t file_size = 54 + image_size;
    
    uint8_t header[54] = {
        'B', 'M',
        file_size & 0xFF, (file_size >> 8) & 0xFF, (file_size >> 16) & 0xFF, (file_size >> 24) & 0xFF,
        0, 0, 0, 0,
        54, 0, 0, 0,
        
        40, 0, 0, 0,
        width & 0xFF, (width >> 8) & 0xFF, (width >> 16) & 0xFF, (width >> 24) & 0xFF,
        
        (-height) & 0xFF, ((-height) >> 8) & 0xFF, ((-height) >> 16) & 0xFF, ((-height) >> 24) & 0xFF,
        1, 0,
        32, 0,
        0, 0, 0, 0,
        image_size & 0xFF, (image_size >> 8) & 0xFF, (image_size >> 16) & 0xFF, (image_size >> 24) & 0xFF,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0
    };
    
    fwrite(header, 1, 54, fp);
    
    fwrite(pixels, 4, width * height, fp);
    
    fclose(fp);
}

typedef struct {
    double real;
    double imag;
} cpx_t;

static inline cpx_t cpx_add(cpx_t a, cpx_t b) {
    return (cpx_t){ a.real + b.real, a.imag + b.imag };
}

static inline cpx_t cpx_sub(cpx_t a, cpx_t b) {
    return (cpx_t){ a.real - b.real, a.imag - b.imag };
}

static inline cpx_t cpx_mul(cpx_t a, cpx_t b) {
    return (cpx_t){ a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real };
}

static inline double cpx_abs_square(cpx_t a) {
    return a.real * a.real + a.imag * a.imag;
}

int calculate_mandelbrot(int x, int y, int max_iter) {
    double scale = 2.2 / HEIGHT;
    double real = (x - WIDTH / 2.0) * scale - 0.5;
    double imag = (y - HEIGHT / 2.0) * scale;
    
    cpx_t z = {0};
    cpx_t c = {real, imag};
    
    int i;
    for (i = 0; i < max_iter; ++i) {
        cpx_t temp = cpx_mul(z, z);
        z = cpx_add(temp, c);
        if (cpx_abs_square(z) > 4.0) {
            break;
        }
    }
    
    return i;
}

int main() {
    uint32_t *buffer = (uint32_t*)malloc(WIDTH * HEIGHT * sizeof(uint32_t));
    
    for (int x = 0; x < WIDTH; ++x) {
        for (int y = 0; y < HEIGHT; ++y) {
            int iter = calculate_mandelbrot(x, y, MAX_ITER);
            
            if (iter == MAX_ITER) {
                buffer[y * WIDTH + x] = 0x00000000;
            } else {
                uint8_t c = iter * 255 / MAX_ITER;
                buffer[y * WIDTH + x] = (c << 16) | (c << 8) | c;
            }
        }
    }
    
    save_bmp32("mandelbrot.bmp", buffer, WIDTH, HEIGHT);
    
    free(buffer);
    return 0;
}
