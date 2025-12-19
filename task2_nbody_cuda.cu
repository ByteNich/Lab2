/**
 * Задание 2: Задача N тел (CUDA)
 * 
 * Моделирование движения N материальных точек под действием
 * гравитационного притяжения. Метод Эйлера 1 порядка.
 * 
 * Компиляция: nvcc -O2 -o task2_nbody_cuda task2_nbody_cuda.cu -lm
 * Запуск: ./task2_nbody_cuda tend input.txt
 * 
 * Формат входного файла:
 *   n
 *   m1 x1 y1 z1 vx1 vy1 vz1
 *   m2 x2 y2 z2 vx2 vy2 vz2
 *   ...
 * 
 * Вывод: trajectory_cuda.csv
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <cuda_runtime.h>

/* Гравитационная постоянная */
#define G 6.67430e-11

/* Шаг по времени */
#define DT 0.001

/* Softening parameter */
#define SOFTENING 1e-9

/* Размер блока CUDA */
#define BLOCK_SIZE 256

/* Макрос для проверки ошибок CUDA */
#define CUDA_CHECK(call) \
    do { \
        cudaError_t err = call; \
        if (err != cudaSuccess) { \
            fprintf(stderr, "CUDA error at %s:%d: %s\n", \
                    __FILE__, __LINE__, cudaGetErrorString(err)); \
            exit(1); \
        } \
    } while(0)

/* Структура для хранения данных тела (SoA для лучшей coalesced памяти) */
typedef struct {
    double *m;   /* массы */
    double *x, *y, *z;    /* координаты */
    double *vx, *vy, *vz; /* скорости */
    double *fx, *fy, *fz; /* силы */
} Bodies;

/**
 * CUDA ядро для вычисления сил.
 * Каждый поток вычисляет силу, действующую на одно тело.
 */
__global__ void compute_forces_kernel(
    double *m, double *x, double *y, double *z,
    double *fx, double *fy, double *fz, int n)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    
    if (i >= n) return;
    
    double xi = x[i], yi = y[i], zi = z[i];
    double mi = m[i];
    double fx_i = 0.0, fy_i = 0.0, fz_i = 0.0;
    
    for (int j = 0; j < n; j++) {
        if (i == j) continue;
        
        double dx = x[j] - xi;
        double dy = y[j] - yi;
        double dz = z[j] - zi;
        
        double dist_sq = dx*dx + dy*dy + dz*dz + SOFTENING;
        double dist = sqrt(dist_sq);
        double dist_cubed = dist_sq * dist;
        
        double f = G * mi * m[j] / dist_cubed;
        
        fx_i += f * dx;
        fy_i += f * dy;
        fz_i += f * dz;
    }
    
    fx[i] = fx_i;
    fy[i] = fy_i;
    fz[i] = fz_i;
}

/**
 * CUDA ядро с использованием shared memory для оптимизации.
 * Тела обрабатываются блоками (tile-based approach).
 */
__global__ void compute_forces_kernel_shared(
    double *m, double *x, double *y, double *z,
    double *fx, double *fy, double *fz, int n)
{
    __shared__ double sh_x[BLOCK_SIZE];
    __shared__ double sh_y[BLOCK_SIZE];
    __shared__ double sh_z[BLOCK_SIZE];
    __shared__ double sh_m[BLOCK_SIZE];
    
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    int tid = threadIdx.x;
    
    double xi, yi, zi, mi;
    double fx_i = 0.0, fy_i = 0.0, fz_i = 0.0;
    
    if (i < n) {
        xi = x[i]; yi = y[i]; zi = z[i]; mi = m[i];
    }
    
    /* Обрабатываем тела блоками */
    for (int tile = 0; tile < (n + BLOCK_SIZE - 1) / BLOCK_SIZE; tile++) {
        int j = tile * BLOCK_SIZE + tid;
        
        /* Загружаем данные в shared memory */
        if (j < n) {
            sh_x[tid] = x[j];
            sh_y[tid] = y[j];
            sh_z[tid] = z[j];
            sh_m[tid] = m[j];
        } else {
            sh_m[tid] = 0.0;  /* Защита от выхода за границы */
        }
        
        __syncthreads();
        
        /* Вычисляем взаимодействие с телами в текущем tile */
        if (i < n) {
            for (int k = 0; k < BLOCK_SIZE && (tile * BLOCK_SIZE + k) < n; k++) {
                int j_global = tile * BLOCK_SIZE + k;
                if (j_global == i) continue;
                
                double dx = sh_x[k] - xi;
                double dy = sh_y[k] - yi;
                double dz = sh_z[k] - zi;
                
                double dist_sq = dx*dx + dy*dy + dz*dz + SOFTENING;
                double dist = sqrt(dist_sq);
                double dist_cubed = dist_sq * dist;
                
                double f = G * mi * sh_m[k] / dist_cubed;
                
                fx_i += f * dx;
                fy_i += f * dy;
                fz_i += f * dz;
            }
        }
        
        __syncthreads();
    }
    
    if (i < n) {
        fx[i] = fx_i;
        fy[i] = fy_i;
        fz[i] = fz_i;
    }
}

/**
 * CUDA ядро для обновления скоростей и координат (шаг Эйлера).
 */
__global__ void euler_step_kernel(
    double *m, double *x, double *y, double *z,
    double *vx, double *vy, double *vz,
    double *fx, double *fy, double *fz,
    int n, double dt)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    
    if (i >= n) return;
    
    double mi = m[i];
    
    /* Обновляем скорости */
    vx[i] += (fx[i] / mi) * dt;
    vy[i] += (fy[i] / mi) * dt;
    vz[i] += (fz[i] / mi) * dt;
    
    /* Обновляем координаты */
    x[i] += vx[i] * dt;
    y[i] += vy[i] * dt;
    z[i] += vz[i] * dt;
}

/**
 * Выделяет память на GPU и копирует данные.
 */
void allocate_and_copy_to_gpu(Bodies *h, Bodies *d, int n) {
    size_t size = n * sizeof(double);
    
    CUDA_CHECK(cudaMalloc(&d->m, size));
    CUDA_CHECK(cudaMalloc(&d->x, size));
    CUDA_CHECK(cudaMalloc(&d->y, size));
    CUDA_CHECK(cudaMalloc(&d->z, size));
    CUDA_CHECK(cudaMalloc(&d->vx, size));
    CUDA_CHECK(cudaMalloc(&d->vy, size));
    CUDA_CHECK(cudaMalloc(&d->vz, size));
    CUDA_CHECK(cudaMalloc(&d->fx, size));
    CUDA_CHECK(cudaMalloc(&d->fy, size));
    CUDA_CHECK(cudaMalloc(&d->fz, size));
    
    CUDA_CHECK(cudaMemcpy(d->m, h->m, size, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d->x, h->x, size, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d->y, h->y, size, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d->z, h->z, size, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d->vx, h->vx, size, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d->vy, h->vy, size, cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d->vz, h->vz, size, cudaMemcpyHostToDevice));
}

/**
 * Копирует координаты с GPU на хост.
 */
void copy_positions_to_host(Bodies *d, Bodies *h, int n) {
    size_t size = n * sizeof(double);
    CUDA_CHECK(cudaMemcpy(h->x, d->x, size, cudaMemcpyDeviceToHost));
    CUDA_CHECK(cudaMemcpy(h->y, d->y, size, cudaMemcpyDeviceToHost));
}

/**
 * Освобождает память GPU.
 */
void free_gpu_memory(Bodies *d) {
    cudaFree(d->m);
    cudaFree(d->x);
    cudaFree(d->y);
    cudaFree(d->z);
    cudaFree(d->vx);
    cudaFree(d->vy);
    cudaFree(d->vz);
    cudaFree(d->fx);
    cudaFree(d->fy);
    cudaFree(d->fz);
}

/**
 * Читает начальные условия из файла.
 */
int read_input(const char *filename, Bodies *h, int *n) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Ошибка: не удалось открыть файл %s\n", filename);
        return -1;
    }
    
    if (fscanf(fp, "%d", n) != 1 || *n <= 0) {
        fprintf(stderr, "Ошибка: некорректное число тел\n");
        fclose(fp);
        return -1;
    }
    
    size_t size = *n * sizeof(double);
    h->m = (double *)malloc(size);
    h->x = (double *)malloc(size);
    h->y = (double *)malloc(size);
    h->z = (double *)malloc(size);
    h->vx = (double *)malloc(size);
    h->vy = (double *)malloc(size);
    h->vz = (double *)malloc(size);
    
    for (int i = 0; i < *n; i++) {
        if (fscanf(fp, "%lf %lf %lf %lf %lf %lf %lf",
                   &h->m[i], &h->x[i], &h->y[i], &h->z[i],
                   &h->vx[i], &h->vy[i], &h->vz[i]) != 7) {
            fprintf(stderr, "Ошибка чтения данных тела %d\n", i + 1);
            fclose(fp);
            return -1;
        }
    }
    
    fclose(fp);
    return 0;
}

void free_host_memory(Bodies *h) {
    free(h->m);
    free(h->x);
    free(h->y);
    free(h->z);
    free(h->vx);
    free(h->vy);
    free(h->vz);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Использование: %s tend input.txt\n", argv[0]);
        fprintf(stderr, "  tend      — конечное время моделирования\n");
        fprintf(stderr, "  input.txt — файл с начальными условиями\n");
        return 1;
    }
    
    double tend = atof(argv[1]);
    const char *input_file = argv[2];
    
    if (tend <= 0) {
        fprintf(stderr, "Ошибка: tend должно быть положительным\n");
        return 1;
    }
    
    /* Вывод информации о GPU */
    int device;
    cudaDeviceProp prop;
    CUDA_CHECK(cudaGetDevice(&device));
    CUDA_CHECK(cudaGetDeviceProperties(&prop, device));
    printf("GPU: %s\n", prop.name);
    printf("Compute capability: %d.%d\n", prop.major, prop.minor);
    printf("Multiprocessors: %d\n", prop.multiProcessorCount);
    printf("\n");
    
    /* Читаем входные данные */
    Bodies h_bodies, d_bodies;
    int n;
    
    if (read_input(input_file, &h_bodies, &n) != 0) {
        return 1;
    }
    
    /* Выделяем память на GPU */
    allocate_and_copy_to_gpu(&h_bodies, &d_bodies, n);
    
    /* Параметры запуска ядер */
    int blocks = (n + BLOCK_SIZE - 1) / BLOCK_SIZE;
    
    /* Открываем файл для записи */
    FILE *out = fopen("trajectory_cuda.csv", "w");
    if (!out) {
        fprintf(stderr, "Ошибка открытия файла для записи\n");
        free_gpu_memory(&d_bodies);
        free_host_memory(&h_bodies);
        return 1;
    }
    
    /* Заголовок CSV */
    fprintf(out, "t");
    for (int i = 0; i < n; i++) {
        fprintf(out, ",x%d,y%d", i + 1, i + 1);
    }
    fprintf(out, "\n");
    
    /* Определяем интервал записи */
    int steps = (int)(tend / DT);
    int output_interval = steps / 1000;
    if (output_interval < 1) output_interval = 1;
    
    /* Создаём CUDA events для измерения времени */
    cudaEvent_t start, stop;
    CUDA_CHECK(cudaEventCreate(&start));
    CUDA_CHECK(cudaEventCreate(&stop));
    
    CUDA_CHECK(cudaEventRecord(start));
    
    /* Основной цикл моделирования */
    double t = 0.0;
    int step = 0;
    
    while (t <= tend) {
        /* Записываем состояние */
        if (step % output_interval == 0) {
            copy_positions_to_host(&d_bodies, &h_bodies, n);
            
            fprintf(out, "%.6f", t);
            for (int i = 0; i < n; i++) {
                fprintf(out, ",%.10e,%.10e", h_bodies.x[i], h_bodies.y[i]);
            }
            fprintf(out, "\n");
        }
        
        /* Вычисляем силы (используем оптимизированное ядро со shared memory) */
        compute_forces_kernel_shared<<<blocks, BLOCK_SIZE>>>(
            d_bodies.m, d_bodies.x, d_bodies.y, d_bodies.z,
            d_bodies.fx, d_bodies.fy, d_bodies.fz, n);
        
        /* Делаем шаг Эйлера */
        euler_step_kernel<<<blocks, BLOCK_SIZE>>>(
            d_bodies.m, d_bodies.x, d_bodies.y, d_bodies.z,
            d_bodies.vx, d_bodies.vy, d_bodies.vz,
            d_bodies.fx, d_bodies.fy, d_bodies.fz, n, DT);
        
        t += DT;
        step++;
    }
    
    CUDA_CHECK(cudaEventRecord(stop));
    CUDA_CHECK(cudaEventSynchronize(stop));
    
    float gpu_time;
    CUDA_CHECK(cudaEventElapsedTime(&gpu_time, start, stop));
    
    fclose(out);
    
    /* Вывод статистики */
    printf("Задача N тел (CUDA)\n");
    printf("===================\n");
    printf("Число тел: %d\n", n);
    printf("Время моделирования: 0 — %.3f\n", tend);
    printf("Шаг по времени: %.6f\n", DT);
    printf("Всего шагов: %d\n", step);
    printf("Время GPU: %.3f мс (%.6f сек)\n", gpu_time, gpu_time / 1000.0);
    printf("Результат сохранён в trajectory_cuda.csv\n");
    
    /* Освобождаем память */
    CUDA_CHECK(cudaEventDestroy(start));
    CUDA_CHECK(cudaEventDestroy(stop));
    free_gpu_memory(&d_bodies);
    free_host_memory(&h_bodies);
    
    return 0;
}
