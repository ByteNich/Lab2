# Лабораторная работа №2

Параллельное программирование: OpenMP, CUDA, pthreads

## Структура проекта

```
lab2/
├── task1_mandelbrot.c    # Множество Мандельброта (OpenMP)
├── task2_nbody_omp.c     # Задача N тел (OpenMP)
├── task2_nbody_cuda.cu   # Задача N тел (CUDA)
├── task3_rwlock.c        # Реализация rwlock (pthreads)
├── Makefile              # Сборка проекта
├── run_experiments.sh    # Скрипт экспериментов
├── plot_results.py       # Построение графиков
├── test_bodies.txt       # Тестовые данные для N тел
└── README.md
```

## Компиляция

```bash
# Все задания (без CUDA)
make

# Только CUDA версия (требуется nvcc)
make cuda

# Отдельные задания
make task1_mandelbrot
make task2_nbody_omp
make task3_rwlock
```

## Задание 1: Множество Мандельброта (1 балл)

Параллельная программа с OpenMP для нахождения множества Мандельброта.

### Запуск

```bash
./task1_mandelbrot nthreads npoints
```

- `nthreads` — количество потоков
- `npoints` — количество точек по каждой оси

### Пример

```bash
./task1_mandelbrot 4 1000
```

### Выход

Файл `mandelbrot.csv` с координатами точек множества.

### Алгоритм

Множество Мандельброта — совокупность всех c ∈ ℂ, для которых последовательность:
```
z_{n+1} = z_n² + c,  z_0 = 0
```
остаётся ограниченной (|z_n| < 2 для всех n).

## Задание 2: Задача N тел (3 балла)

Моделирование движения N материальных точек под действием гравитации.

### OpenMP версия (1 балл)

```bash
./task2_nbody_omp tend input.txt [nthreads]
```

- `tend` — конечное время моделирования
- `input.txt` — файл с начальными условиями
- `nthreads` — число потоков (опционально)

### CUDA версия (2 балла)

```bash
./task2_nbody_cuda tend input.txt
```

### Формат входного файла

```
n
m1 x1 y1 z1 vx1 vy1 vz1
m2 x2 y2 z2 vx2 vy2 vz2
...
```

### Пример

```bash
# OpenMP
./task2_nbody_omp 10.0 test_bodies.txt 4

# CUDA
./task2_nbody_cuda 10.0 test_bodies.txt
```

### Выход

Файл `trajectory.csv` (или `trajectory_cuda.csv`):
```
t,x1,y1,x2,y2,...,xn,yn
```

### Алгоритм

- Закон всемирного тяготения: F = G·m₁·m₂/r²
- Интегрирование методом Эйлера 1 порядка
- Оптимизация: использование третьего закона Ньютона (F_pq = -F_qp)
- CUDA: tile-based подход с shared memory

## Задание 3: Блокировка чтения-записи (2 балла)

Собственная реализация rwlock с тестированием на односвязном списке.

### Запуск

```bash
./task3_rwlock nthreads noperations read_percent
```

- `nthreads` — число потоков
- `noperations` — общее число операций
- `read_percent` — процент операций чтения (0-100)

### Пример

```bash
./task3_rwlock 4 100000 80
```

### Структура rwlock

```c
typedef struct {
    pthread_mutex_t mutex;       // Основной мьютекс
    pthread_cond_t readers_cond; // Условная переменная для читателей
    pthread_cond_t writers_cond; // Условная переменная для писателей
    int readers_count;           // Текущее число активных читателей
    int readers_waiting;         // Число ожидающих читателей
    int writers_waiting;         // Число ожидающих писателей
    int writer_active;           // Флаг: писатель владеет блокировкой
} my_rwlock_t;
```

### Политика приоритетов

- Писатели имеют приоритет над читателями (избежание голодания писателей)
- Множество читателей могут работать одновременно
- Только один писатель может работать (эксклюзивный доступ)

## Запуск экспериментов

```bash
chmod +x run_experiments.sh
./run_experiments.sh
```

Результаты сохраняются в директории `results/`.

## Построение графиков

```bash
# Все графики
python3 plot_results.py

# Конкретное задание
python3 plot_results.py 1
python3 plot_results.py 2
python3 plot_results.py 3

# Визуализация множества Мандельброта
python3 plot_results.py mandelbrot
```

## Требования

- GCC с поддержкой OpenMP
- CUDA Toolkit (для CUDA версии)
- Python 3 с numpy, matplotlib

### Установка зависимостей (Ubuntu/Debian)

```bash
# Компилятор и OpenMP
sudo apt install gcc libomp-dev

# CUDA (опционально)
sudo apt install nvidia-cuda-toolkit

# Python
pip3 install numpy matplotlib
```

## Очистка

```bash
make clean
```

Лабораторная работа №2 по параллельному программированию
