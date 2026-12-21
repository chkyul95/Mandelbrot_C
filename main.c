#include <omp.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include <windows.h>

#include <complex.h>

#define WIDTH 1920
#define HEIGHT 1080

#define MAX_ITER 2048

double get_elapsed_ms(LARGE_INTEGER start, LARGE_INTEGER end, LARGE_INTEGER freq) {
    return (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)freq.QuadPart;
}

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

int calculate_mandelbrot(double real, double imag, int max_iter) {
    double q = (real - 0.25) * (real - 0.25) + imag * imag;
    if (q * (q + (real - 0.25)) <= 0.25 * imag * imag) {
        return max_iter;
    }
    if ((real + 1.0) * (real + 1.0) + imag * imag <= 0.0625) {
        return max_iter;
    }
    
    double complex z = 0.0 + 0.0 * 1.0fi;
    double complex c = real + imag * 1.0fi;
    
    int i;
    for (i = 0; i < max_iter; ++i) {
        z = z * z + c;
        if (creal(z) * creal(z) + cimag(z) * cimag(z) > 4.0) {
            break;
        }
    }
    
    return i;
}

int main() {
    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    
    uint32_t *buffer = (uint32_t*)malloc(WIDTH * HEIGHT * sizeof(uint32_t));
    
    QueryPerformanceCounter(&start);
    
    double scale = 2.2 / HEIGHT;
    
    #pragma omp parallel for schedule(dynamic, 16)
    for (int y = 0; y < HEIGHT; ++y) {
        double imag = (y - HEIGHT / 2.0) * scale;
        
        for (int x = 0; x < WIDTH; ++x) {
            double real = (x - WIDTH / 2.0) * scale - 0.5;
            
            int iter = calculate_mandelbrot(real, imag, MAX_ITER);
            
            if (iter == MAX_ITER) {
                buffer[y * WIDTH + x] = 0x00000000;
            } else {
                uint8_t c = iter * 255 / MAX_ITER;
                buffer[y * WIDTH + x] = (c << 16) | (c << 8) | c;
            }
        }
    }
    
    QueryPerformanceCounter(&end);
    
    save_bmp32("mandelbrot.bmp", buffer, WIDTH, HEIGHT);
    
    printf("Calculation time: %.3f ms\n", get_elapsed_ms(start, end, freq));
    
    free(buffer);
    return 0;
}
