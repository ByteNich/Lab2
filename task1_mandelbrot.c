/**
 * Задание 1: Множество Мандельброта (OpenMP)
 * 
 * Множество Мандельброта — совокупность всех c ∈ C, для которых
 * последовательность z_{n+1} = z_n^2 + c ограничена.
 * Число c принадлежит множеству, если |z_n| < 2 для всех n.
 * 
 * Компиляция: gcc -fopenmp -O2 -o task1_mandelbrot task1_mandelbrot.c -lm
 * Запуск: ./task1_mandelbrot nthreads npoints
 * Вывод: mandelbrot.csv с координатами точек множества
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>
#include <string.h>

/* Максимальное число итераций для проверки принадлежности множеству */
#define MAX_ITERATIONS 1000

/* Границы области комплексной плоскости */
#define X_MIN -2.0
#define X_MAX 1.0
#define Y_MIN -1.5
#define Y_MAX 1.5

/**
 * Проверяет, принадлежит ли точка c = (cx, cy) множеству Мандельброта.
 * Возвращает 1, если принадлежит, 0 — иначе.
 */
int is_in_mandelbrot(double cx, double cy) {
    double zx = 0.0;
    double zy = 0.0;
    double zx_new;
    
    for (int n = 0; n < MAX_ITERATIONS; n++) {
        /* |z|^2 = zx^2 + zy^2 */
        if (zx * zx + zy * zy > 4.0) {
            return 0;  /* Вышли за границу, не принадлежит */
        }
        
        /* z_{n+1} = z_n^2 + c */
        /* (zx + i*zy)^2 = zx^2 - zy^2 + 2*i*zx*zy */
        zx_new = zx * zx - zy * zy + cx;
        zy = 2.0 * zx * zy + cy;
        zx = zx_new;
    }
    
    return 1;  /* Осталась ограниченной, принадлежит множеству */
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Использование: %s nthreads npoints\n", argv[0]);
        fprintf(stderr, "  nthreads — количество потоков\n");
        fprintf(stderr, "  npoints  — количество точек по каждой оси\n");
        return 1;
    }
    
    int nthreads = atoi(argv[1]);
    int npoints = atoi(argv[2]);
    
    if (nthreads <= 0 || npoints <= 0) {
        fprintf(stderr, "Ошибка: nthreads и npoints должны быть положительными\n");
        return 1;
    }
    
    /* Устанавливаем число потоков */
    omp_set_num_threads(nthreads);
    
    /* Шаг сетки */
    double dx = (X_MAX - X_MIN) / (npoints - 1);
    double dy = (Y_MAX - Y_MIN) / (npoints - 1);
    
    /* Массив для хранения точек множества (максимум npoints^2) */
    /* Каждая точка: (x, y) */
    double *points_x = (double *)malloc(npoints * npoints * sizeof(double));
    double *points_y = (double *)malloc(npoints * npoints * sizeof(double));
    
    if (!points_x || !points_y) {
        fprintf(stderr, "Ошибка выделения памяти\n");
        return 1;
    }
    
    int total_points = 0;
    double start_time, end_time;
    
    start_time = omp_get_wtime();
    
    /* Параллельный обход всех точек сетки */
    #pragma omp parallel
    {
        /* Локальный буфер для каждого потока */
        double *local_x = (double *)malloc(npoints * npoints * sizeof(double));
        double *local_y = (double *)malloc(npoints * npoints * sizeof(double));
        int local_count = 0;
        
        #pragma omp for schedule(dynamic, 16) nowait
        for (int i = 0; i < npoints; i++) {
            double cx = X_MIN + i * dx;
            
            for (int j = 0; j < npoints; j++) {
                double cy = Y_MIN + j * dy;
                
                if (is_in_mandelbrot(cx, cy)) {
                    local_x[local_count] = cx;
                    local_y[local_count] = cy;
                    local_count++;
                }
            }
        }
        
        /* Объединяем результаты в общий массив */
        #pragma omp critical
        {
            for (int k = 0; k < local_count; k++) {
                points_x[total_points] = local_x[k];
                points_y[total_points] = local_y[k];
                total_points++;
            }
        }
        
        free(local_x);
        free(local_y);
    }
    
    end_time = omp_get_wtime();
    
    /* Записываем результаты в CSV */
    FILE *fp = fopen("mandelbrot.csv", "w");
    if (!fp) {
        fprintf(stderr, "Ошибка открытия файла для записи\n");
        free(points_x);
        free(points_y);
        return 1;
    }
    
    fprintf(fp, "x,y\n");
    for (int i = 0; i < total_points; i++) {
        fprintf(fp, "%.10f,%.10f\n", points_x[i], points_y[i]);
    }
    fclose(fp);
    
    /* Вывод статистики */
    printf("Множество Мандельброта\n");
    printf("======================\n");
    printf("Потоков: %d\n", nthreads);
    printf("Точек сетки: %d x %d = %d\n", npoints, npoints, npoints * npoints);
    printf("Найдено точек множества: %d\n", total_points);
    printf("Время выполнения: %.6f сек\n", end_time - start_time);
    printf("Результат сохранён в mandelbrot.csv\n");
    
    free(points_x);
    free(points_y);
    
    return 0;
}
