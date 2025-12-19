# Makefile для лабораторной работы №2
# OpenMP, CUDA, pthreads

CC = gcc
NVCC = nvcc
CFLAGS = -O2 -Wall
OMPFLAGS = -fopenmp
PTHFLAGS = -pthread
LDFLAGS = -lm

# CUDA флаги
NVCCFLAGS = -O2

# Цели
all: task1_mandelbrot task2_nbody_omp task3_rwlock

# Задание 1: Множество Мандельброта (OpenMP)
task1_mandelbrot: task1_mandelbrot.c
	$(CC) $(CFLAGS) $(OMPFLAGS) -o $@ $< $(LDFLAGS)

# Задание 2: Задача N тел (OpenMP)
task2_nbody_omp: task2_nbody_omp.c
	$(CC) $(CFLAGS) $(OMPFLAGS) -o $@ $< $(LDFLAGS)

# Задание 2: Задача N тел (CUDA)
# Раскомментируйте, если есть nvcc
task2_nbody_cuda: task2_nbody_cuda.cu
	$(NVCC) $(NVCCFLAGS) -o $@ $< $(LDFLAGS)

# Задание 3: rwlock (pthreads)
task3_rwlock: task3_rwlock.c
	$(CC) $(CFLAGS) $(PTHFLAGS) -o $@ $< $(LDFLAGS)

# Сборка с CUDA (если доступен)
cuda: task2_nbody_cuda

# Очистка
clean:
	rm -f task1_mandelbrot task2_nbody_omp task2_nbody_cuda task3_rwlock
	rm -f *.csv *.txt *.png

# Тестовый запуск
test: all
	@echo "=== Тест задания 1: Мандельброта ==="
	./task1_mandelbrot 4 500
	@echo ""
	@echo "=== Тест задания 2: N тел (OpenMP) ==="
	./task2_nbody_omp 1.0 test_bodies.txt 4
	@echo ""
	@echo "=== Тест задания 3: rwlock ==="
	./task3_rwlock 4 100000 80

# Создание тестового файла для задачи N тел
test_bodies.txt:
	@echo "3" > test_bodies.txt
	@echo "1.989e30 0 0 0 0 0 0" >> test_bodies.txt
	@echo "5.972e24 1.496e11 0 0 0 29780 0" >> test_bodies.txt
	@echo "7.342e22 1.496e11 3.844e8 0 0 30802 0" >> test_bodies.txt
	@echo "Создан test_bodies.txt (Солнце, Земля, Луна)"

.PHONY: all clean test cuda
