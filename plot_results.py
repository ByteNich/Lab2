#!/usr/bin/env python3
"""
Скрипт для построения графиков производительности
Лабораторная работа №2
"""

import os
import sys
import numpy as np
import matplotlib.pyplot as plt

def plot_task1():
    """Графики для задания 1: Мандельброта"""
    filename = 'results/task1_results.csv'
    if not os.path.exists(filename):
        print(f"Файл {filename} не найден")
        return
    
    data = np.genfromtxt(filename, delimiter=',', skip_header=1)
    threads = data[:, 0].astype(int)
    times = data[:, 1]
    
    # Вычисляем ускорение и эффективность
    t1 = times[0]
    speedup = t1 / times
    efficiency = speedup / threads * 100
    
    fig, axes = plt.subplots(1, 3, figsize=(14, 4))
    
    # Время выполнения
    axes[0].plot(threads, times, 'bo-', linewidth=2, markersize=8)
    axes[0].set_xlabel('Число потоков')
    axes[0].set_ylabel('Время (сек)')
    axes[0].set_title('Время выполнения')
    axes[0].grid(True, alpha=0.3)
    axes[0].set_xticks(threads)
    
    # Ускорение
    axes[1].plot(threads, speedup, 'go-', linewidth=2, markersize=8, label='Реальное')
    axes[1].plot(threads, threads, 'r--', linewidth=1, label='Идеальное')
    axes[1].set_xlabel('Число потоков')
    axes[1].set_ylabel('Ускорение')
    axes[1].set_title('Ускорение (Speedup)')
    axes[1].legend()
    axes[1].grid(True, alpha=0.3)
    axes[1].set_xticks(threads)
    
    # Эффективность
    axes[2].bar(threads, efficiency, color='purple', alpha=0.7)
    axes[2].axhline(y=100, color='r', linestyle='--', label='Идеал')
    axes[2].set_xlabel('Число потоков')
    axes[2].set_ylabel('Эффективность (%)')
    axes[2].set_title('Параллельная эффективность')
    axes[2].set_xticks(threads)
    axes[2].grid(True, alpha=0.3, axis='y')
    
    plt.suptitle('Задание 1: Множество Мандельброта (OpenMP)', fontsize=14, fontweight='bold')
    plt.tight_layout()
    plt.savefig('results/task1_plots.png', dpi=150, bbox_inches='tight')
    print("Сохранено: results/task1_plots.png")


def plot_task2():
    """Графики для задания 2: N тел (OpenMP)"""
    filename = 'results/task2_omp_results.csv'
    if not os.path.exists(filename):
        print(f"Файл {filename} не найден")
        return
    
    data = np.genfromtxt(filename, delimiter=',', skip_header=1)
    threads = data[:, 0].astype(int)
    times = data[:, 1]
    
    t1 = times[0]
    speedup = t1 / times
    efficiency = speedup / threads * 100
    
    fig, axes = plt.subplots(1, 3, figsize=(14, 4))
    
    axes[0].plot(threads, times, 'bo-', linewidth=2, markersize=8)
    axes[0].set_xlabel('Число потоков')
    axes[0].set_ylabel('Время (сек)')
    axes[0].set_title('Время выполнения')
    axes[0].grid(True, alpha=0.3)
    axes[0].set_xticks(threads)
    
    axes[1].plot(threads, speedup, 'go-', linewidth=2, markersize=8, label='Реальное')
    axes[1].plot(threads, threads, 'r--', linewidth=1, label='Идеальное')
    axes[1].set_xlabel('Число потоков')
    axes[1].set_ylabel('Ускорение')
    axes[1].set_title('Ускорение (Speedup)')
    axes[1].legend()
    axes[1].grid(True, alpha=0.3)
    axes[1].set_xticks(threads)
    
    axes[2].bar(threads, efficiency, color='purple', alpha=0.7)
    axes[2].axhline(y=100, color='r', linestyle='--')
    axes[2].set_xlabel('Число потоков')
    axes[2].set_ylabel('Эффективность (%)')
    axes[2].set_title('Параллельная эффективность')
    axes[2].set_xticks(threads)
    axes[2].grid(True, alpha=0.3, axis='y')
    
    plt.suptitle('Задание 2: Задача N тел (OpenMP)', fontsize=14, fontweight='bold')
    plt.tight_layout()
    plt.savefig('results/task2_omp_plots.png', dpi=150, bbox_inches='tight')
    print("Сохранено: results/task2_omp_plots.png")


def plot_task3():
    """Графики для задания 3: rwlock сравнение"""
    filename = 'results/task3_results.csv'
    if not os.path.exists(filename):
        print(f"Файл {filename} не найден")
        return
    
    data = np.genfromtxt(filename, delimiter=',', skip_header=1)
    
    # Группируем по проценту чтений
    read_pcts = [50, 80, 95]
    
    fig, axes = plt.subplots(1, 3, figsize=(14, 4))
    
    for idx, read_pct in enumerate(read_pcts):
        mask = data[:, 1] == read_pct
        subset = data[mask]
        threads = subset[:, 0].astype(int)
        my_times = subset[:, 2]
        pthread_times = subset[:, 3]
        
        x = np.arange(len(threads))
        width = 0.35
        
        axes[idx].bar(x - width/2, my_times, width, label='Моя реализация', color='steelblue')
        axes[idx].bar(x + width/2, pthread_times, width, label='pthread_rwlock', color='coral')
        
        axes[idx].set_xlabel('Число потоков')
        axes[idx].set_ylabel('Время (сек)')
        axes[idx].set_title(f'Чтения: {read_pct}%')
        axes[idx].set_xticks(x)
        axes[idx].set_xticklabels(threads)
        axes[idx].legend()
        axes[idx].grid(True, alpha=0.3, axis='y')
    
    plt.suptitle('Задание 3: Сравнение rwlock реализаций', fontsize=14, fontweight='bold')
    plt.tight_layout()
    plt.savefig('results/task3_plots.png', dpi=150, bbox_inches='tight')
    print("Сохранено: results/task3_plots.png")


def plot_mandelbrot_set():
    """Визуализация множества Мандельброта из CSV"""
    filename = 'mandelbrot.csv'
    if not os.path.exists(filename):
        print(f"Файл {filename} не найден")
        return
    
    data = np.genfromtxt(filename, delimiter=',', skip_header=1)
    if len(data) == 0:
        print("Нет данных для визуализации")
        return
    
    x = data[:, 0]
    y = data[:, 1]
    
    plt.figure(figsize=(10, 8))
    plt.scatter(x, y, s=0.1, c='black')
    plt.xlabel('Re(c)')
    plt.ylabel('Im(c)')
    plt.title('Множество Мандельброта')
    plt.axis('equal')
    plt.grid(True, alpha=0.3)
    plt.savefig('mandelbrot_visualization.png', dpi=200, bbox_inches='tight')
    print("Сохранено: mandelbrot_visualization.png")


def main():
    if len(sys.argv) > 1:
        task = sys.argv[1]
        if task == '1':
            plot_task1()
        elif task == '2':
            plot_task2()
        elif task == '3':
            plot_task3()
        elif task == 'mandelbrot':
            plot_mandelbrot_set()
        else:
            print(f"Неизвестное задание: {task}")
            print("Использование: python3 plot_results.py [1|2|3|mandelbrot]")
    else:
        # Строим все графики
        print("Построение всех графиков...")
        plot_task1()
        plot_task2()
        plot_task3()
        if os.path.exists('mandelbrot.csv'):
            plot_mandelbrot_set()


if __name__ == '__main__':
    main()
