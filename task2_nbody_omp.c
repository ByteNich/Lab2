/**
 * Задание 2: Задача N тел (OpenMP)
 * 
 * Моделирование движения N материальных точек под действием
 * гравитационного притяжения. Метод Эйлера 1 порядка.
 * 
 * Компиляция: gcc -fopenmp -O2 -o task2_nbody_omp task2_nbody_omp.c -lm
 * Запуск: ./task2_nbody_omp tend input.txt [nthreads]
 * 
 * Формат входного файла:
 *   n
 *   m1 x1 y1 z1 vx1 vy1 vz1
 *   m2 x2 y2 z2 vx2 vy2 vz2
 *   ...
 * 
 * Вывод: trajectory.csv
 *   t x1 y1 x2 y2 ... xn yn
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <omp.h>

/* Гравитационная постоянная */
#define G 6.67430e-11

/* Шаг по времени (подбирается под задачу) */
#define DT 0.001

/* Softening parameter для избежания деления на ноль */
#define SOFTENING 1e-9

typedef struct {
    double m;       /* масса */
    double x, y, z; /* координаты */
    double vx, vy, vz; /* скорости */
} Body;

/**
 * Вычисляет силы, действующие на все тела.
 * Использует третий закон Ньютона: F_pq = -F_qp
 */
void compute_forces(Body *bodies, double *fx, double *fy, double *fz, int n) {
    /* Обнуляем силы */
    for (int i = 0; i < n; i++) {
        fx[i] = 0.0;
        fy[i] = 0.0;
        fz[i] = 0.0;
    }
    
    /* 
     * Используем симметрию: считаем пару (i,j) только один раз.
     * F_ij = -F_ji по третьему закону Ньютона.
     * Это уменьшает число операций вдвое.
     */
    #pragma omp parallel for schedule(dynamic, 4)
    for (int i = 0; i < n; i++) {
        double fx_i = 0.0, fy_i = 0.0, fz_i = 0.0;
        
        for (int j = 0; j < n; j++) {
            if (i == j) continue;
            
            double dx = bodies[j].x - bodies[i].x;
            double dy = bodies[j].y - bodies[i].y;
            double dz = bodies[j].z - bodies[i].z;
            
            double dist_sq = dx*dx + dy*dy + dz*dz + SOFTENING;
            double dist = sqrt(dist_sq);
            double dist_cubed = dist_sq * dist;
            
            /* F = G * m_i * m_j / |r|^3 * (r_j - r_i) */
            double f = G * bodies[i].m * bodies[j].m / dist_cubed;
            
            fx_i += f * dx;
            fy_i += f * dy;
            fz_i += f * dz;
        }
        
        fx[i] = fx_i;
        fy[i] = fy_i;
        fz[i] = fz_i;
    }
}

/**
 * Выполняет один шаг интегрирования методом Эйлера.
 */
void euler_step(Body *bodies, double *fx, double *fy, double *fz, int n, double dt) {
    #pragma omp parallel for
    for (int i = 0; i < n; i++) {
        /* Обновляем скорости: v_new = v_old + (F/m) * dt */
        bodies[i].vx += (fx[i] / bodies[i].m) * dt;
        bodies[i].vy += (fy[i] / bodies[i].m) * dt;
        bodies[i].vz += (fz[i] / bodies[i].m) * dt;
        
        /* Обновляем координаты: r_new = r_old + v * dt */
        bodies[i].x += bodies[i].vx * dt;
        bodies[i].y += bodies[i].vy * dt;
        bodies[i].z += bodies[i].vz * dt;
    }
}

/**
 * Читает начальные условия из файла.
 */
Body* read_input(const char *filename, int *n) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Ошибка: не удалось открыть файл %s\n", filename);
        return NULL;
    }
    
    if (fscanf(fp, "%d", n) != 1 || *n <= 0) {
        fprintf(stderr, "Ошибка: некорректное число тел\n");
        fclose(fp);
        return NULL;
    }
    
    Body *bodies = (Body *)malloc(*n * sizeof(Body));
    if (!bodies) {
        fprintf(stderr, "Ошибка выделения памяти\n");
        fclose(fp);
        return NULL;
    }
    
    for (int i = 0; i < *n; i++) {
        if (fscanf(fp, "%lf %lf %lf %lf %lf %lf %lf",
                   &bodies[i].m,
                   &bodies[i].x, &bodies[i].y, &bodies[i].z,
                   &bodies[i].vx, &bodies[i].vy, &bodies[i].vz) != 7) {
            fprintf(stderr, "Ошибка чтения данных тела %d\n", i + 1);
            free(bodies);
            fclose(fp);
            return NULL;
        }
    }
    
    fclose(fp);
    return bodies;
}

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Использование: %s tend input.txt [nthreads]\n", argv[0]);
        fprintf(stderr, "  tend      — конечное время моделирования\n");
        fprintf(stderr, "  input.txt — файл с начальными условиями\n");
        fprintf(stderr, "  nthreads  — число потоков (опционально)\n");
        return 1;
    }
    
    double tend = atof(argv[1]);
    const char *input_file = argv[2];
    
    if (argc == 4) {
        int nthreads = atoi(argv[3]);
        if (nthreads > 0) {
            omp_set_num_threads(nthreads);
        }
    }
    
    if (tend <= 0) {
        fprintf(stderr, "Ошибка: tend должно быть положительным\n");
        return 1;
    }
    
    /* Читаем входные данные */
    int n;
    Body *bodies = read_input(input_file, &n);
    if (!bodies) {
        return 1;
    }
    
    /* Выделяем память под силы */
    double *fx = (double *)malloc(n * sizeof(double));
    double *fy = (double *)malloc(n * sizeof(double));
    double *fz = (double *)malloc(n * sizeof(double));
    
    if (!fx || !fy || !fz) {
        fprintf(stderr, "Ошибка выделения памяти\n");
        free(bodies);
        return 1;
    }
    
    /* Открываем файл для записи траекторий */
    FILE *out = fopen("trajectory.csv", "w");
    if (!out) {
        fprintf(stderr, "Ошибка открытия файла для записи\n");
        free(bodies);
        free(fx); free(fy); free(fz);
        return 1;
    }
    
    /* Заголовок CSV */
    fprintf(out, "t");
    for (int i = 0; i < n; i++) {
        fprintf(out, ",x%d,y%d", i + 1, i + 1);
    }
    fprintf(out, "\n");
    
    /* Определяем шаг записи (чтобы файл не был слишком большим) */
    int steps = (int)(tend / DT);
    int output_interval = steps / 1000;  /* ~1000 строк в выходном файле */
    if (output_interval < 1) output_interval = 1;
    
    double start_time = omp_get_wtime();
    
    /* Основной цикл моделирования */
    double t = 0.0;
    int step = 0;
    
    while (t <= tend) {
        /* Записываем состояние с определённым интервалом */
        if (step % output_interval == 0) {
            fprintf(out, "%.6f", t);
            for (int i = 0; i < n; i++) {
                fprintf(out, ",%.10e,%.10e", bodies[i].x, bodies[i].y);
            }
            fprintf(out, "\n");
        }
        
        /* Вычисляем силы */
        compute_forces(bodies, fx, fy, fz, n);
        
        /* Делаем шаг интегрирования */
        euler_step(bodies, fx, fy, fz, n, DT);
        
        t += DT;
        step++;
    }
    
    double end_time = omp_get_wtime();
    
    fclose(out);
    
    /* Вывод статистики */
    printf("Задача N тел (OpenMP)\n");
    printf("=====================\n");
    printf("Число тел: %d\n", n);
    printf("Время моделирования: 0 — %.3f\n", tend);
    printf("Шаг по времени: %.6f\n", DT);
    printf("Всего шагов: %d\n", step);
    printf("Потоков OpenMP: %d\n", omp_get_max_threads());
    printf("Время выполнения: %.6f сек\n", end_time - start_time);
    printf("Результат сохранён в trajectory.csv\n");
    
    free(bodies);
    free(fx); free(fy); free(fz);
    
    return 0;
}
