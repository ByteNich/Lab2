#!/bin/bash
# Скрипт для запуска экспериментов и сбора результатов

echo "========================================"
echo "Лабораторная работа №2"
echo "Эксперименты по производительности"
echo "========================================"
echo ""

# Создаём директорию для результатов
mkdir -p results

# Информация о системе
echo "Информация о системе:"
echo "---------------------"
uname -a
echo ""
echo "CPU:"
lscpu | grep -E "Model name|CPU\(s\)|Thread|Core"
echo ""
echo "Память:"
free -h | head -2
echo ""

# ============================================================
# Задание 1: Множество Мандельброта
# ============================================================
echo "========================================"
echo "Задание 1: Множество Мандельброта"
echo "========================================"

NPOINTS=1000
echo "Количество точек: ${NPOINTS}x${NPOINTS}"
echo ""

echo "threads,time" > results/task1_results.csv

for threads in 1 2 4 8; do
    echo -n "Потоков: $threads ... "
    
    # Запускаем 3 раза и берём минимальное время
    min_time=999999
    for run in 1 2 3; do
        output=$(./task1_mandelbrot $threads $NPOINTS 2>&1)
        time=$(echo "$output" | grep "Время выполнения" | awk '{print $3}')
        if (( $(echo "$time < $min_time" | bc -l) )); then
            min_time=$time
        fi
    done
    
    echo "$threads,$min_time" >> results/task1_results.csv
    echo "время: ${min_time} сек"
done

echo ""

# ============================================================
# Задание 2: Задача N тел (OpenMP)
# ============================================================
echo "========================================"
echo "Задание 2: Задача N тел (OpenMP)"
echo "========================================"

# Создаём тестовые данные (100 тел)
echo "Генерация тестовых данных (100 тел)..."
NBODIES=100
echo $NBODIES > test_nbodies.txt
for i in $(seq 1 $NBODIES); do
    mass=$(echo "scale=3; 1e20 + $RANDOM * 1e18" | bc)
    x=$(echo "scale=3; ($RANDOM - 16384) * 1e9" | bc)
    y=$(echo "scale=3; ($RANDOM - 16384) * 1e9" | bc)
    z=0
    vx=$(echo "scale=3; ($RANDOM - 16384) * 100" | bc)
    vy=$(echo "scale=3; ($RANDOM - 16384) * 100" | bc)
    vz=0
    echo "$mass $x $y $z $vx $vy $vz" >> test_nbodies.txt
done

TEND=0.5
echo "Время моделирования: $TEND"
echo ""

echo "threads,time" > results/task2_omp_results.csv

for threads in 1 2 4 8; do
    echo -n "Потоков: $threads ... "
    
    min_time=999999
    for run in 1 2 3; do
        output=$(./task2_nbody_omp $TEND test_nbodies.txt $threads 2>&1)
        time=$(echo "$output" | grep "Время выполнения" | awk '{print $3}')
        if (( $(echo "$time < $min_time" | bc -l) )); then
            min_time=$time
        fi
    done
    
    echo "$threads,$min_time" >> results/task2_omp_results.csv
    echo "время: ${min_time} сек"
done

echo ""

# ============================================================
# Задание 3: rwlock
# ============================================================
echo "========================================"
echo "Задание 3: rwlock сравнение"
echo "========================================"

NOPS=500000

echo "Количество операций: $NOPS"
echo ""

echo "threads,read_percent,my_time,pthread_time" > results/task3_results.csv

for read_pct in 50 80 95; do
    echo "--- Процент чтений: $read_pct% ---"
    
    for threads in 1 2 4 8; do
        echo -n "  Потоков: $threads ... "
        
        output=$(./task3_rwlock $threads $NOPS $read_pct 2>&1)
        my_time=$(echo "$output" | grep "Моя реализация rwlock" | awk '{print $4}')
        pthread_time=$(echo "$output" | grep "pthread_rwlock_t" | awk '{print $2}')
        
        echo "$threads,$read_pct,$my_time,$pthread_time" >> results/task3_results.csv
        echo "my=${my_time}s, pthread=${pthread_time}s"
    done
    echo ""
done

echo "========================================"
echo "Эксперименты завершены!"
echo "Результаты сохранены в директории results/"
echo "========================================"
