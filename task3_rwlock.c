/**
 * Задание 3: Собственная реализация rwlock
 * 
 * Реализация блокировки чтения-записи на базе мьютексов и условных переменных.
 * Тестирование на примере односвязного списка.
 * Сравнение с библиотечной реализацией pthread_rwlock_t.
 * 
 * Компиляция: gcc -pthread -O2 -o task3_rwlock task3_rwlock.c -lm
 * Запуск: ./task3_rwlock nthreads noperations read_percent
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <string.h>
#include <unistd.h>

/* ============================================================
 * Собственная реализация rwlock
 * ============================================================ */

typedef struct {
    pthread_mutex_t mutex;           /* Основной мьютекс */
    pthread_cond_t readers_cond;     /* Условная переменная для читателей */
    pthread_cond_t writers_cond;     /* Условная переменная для писателей */
    int readers_count;               /* Текущее число активных читателей */
    int readers_waiting;             /* Число ожидающих читателей */
    int writers_waiting;             /* Число ожидающих писателей */
    int writer_active;               /* Флаг: писатель владеет блокировкой */
} my_rwlock_t;

/**
 * Инициализирует rwlock.
 */
int my_rwlock_init(my_rwlock_t *lock) {
    int ret;
    
    ret = pthread_mutex_init(&lock->mutex, NULL);
    if (ret != 0) return ret;
    
    ret = pthread_cond_init(&lock->readers_cond, NULL);
    if (ret != 0) {
        pthread_mutex_destroy(&lock->mutex);
        return ret;
    }
    
    ret = pthread_cond_init(&lock->writers_cond, NULL);
    if (ret != 0) {
        pthread_mutex_destroy(&lock->mutex);
        pthread_cond_destroy(&lock->readers_cond);
        return ret;
    }
    
    lock->readers_count = 0;
    lock->readers_waiting = 0;
    lock->writers_waiting = 0;
    lock->writer_active = 0;
    
    return 0;
}

/**
 * Уничтожает rwlock.
 */
int my_rwlock_destroy(my_rwlock_t *lock) {
    pthread_mutex_destroy(&lock->mutex);
    pthread_cond_destroy(&lock->readers_cond);
    pthread_cond_destroy(&lock->writers_cond);
    return 0;
}

/**
 * Захватывает блокировку на чтение.
 * Блокируется, если есть активный или ожидающий писатель.
 */
int my_rwlock_rdlock(my_rwlock_t *lock) {
    pthread_mutex_lock(&lock->mutex);
    
    lock->readers_waiting++;
    
    /* Ждём, пока писатель активен или есть ожидающие писатели */
    /* Приоритет писателям, чтобы избежать их голодания */
    while (lock->writer_active || lock->writers_waiting > 0) {
        pthread_cond_wait(&lock->readers_cond, &lock->mutex);
    }
    
    lock->readers_waiting--;
    lock->readers_count++;
    
    pthread_mutex_unlock(&lock->mutex);
    return 0;
}

/**
 * Захватывает блокировку на запись.
 * Блокируется, если есть активные читатели или писатель.
 */
int my_rwlock_wrlock(my_rwlock_t *lock) {
    pthread_mutex_lock(&lock->mutex);
    
    lock->writers_waiting++;
    
    /* Ждём, пока есть читатели или активный писатель */
    while (lock->readers_count > 0 || lock->writer_active) {
        pthread_cond_wait(&lock->writers_cond, &lock->mutex);
    }
    
    lock->writers_waiting--;
    lock->writer_active = 1;
    
    pthread_mutex_unlock(&lock->mutex);
    return 0;
}

/**
 * Освобождает блокировку (чтения или записи).
 */
int my_rwlock_unlock(my_rwlock_t *lock) {
    pthread_mutex_lock(&lock->mutex);
    
    if (lock->writer_active) {
        /* Освобождаем блокировку записи */
        lock->writer_active = 0;
        
        /* Если есть ожидающие писатели, пробуждаем одного */
        if (lock->writers_waiting > 0) {
            pthread_cond_signal(&lock->writers_cond);
        } else {
            /* Иначе пробуждаем всех читателей */
            pthread_cond_broadcast(&lock->readers_cond);
        }
    } else {
        /* Освобождаем блокировку чтения */
        lock->readers_count--;
        
        /* Если это был последний читатель и есть ожидающие писатели */
        if (lock->readers_count == 0 && lock->writers_waiting > 0) {
            pthread_cond_signal(&lock->writers_cond);
        }
    }
    
    pthread_mutex_unlock(&lock->mutex);
    return 0;
}

/* ============================================================
 * Односвязный список
 * ============================================================ */

typedef struct node {
    int data;
    struct node *next;
} Node;

typedef struct {
    Node *head;
} LinkedList;

/**
 * Инициализирует пустой список.
 */
void list_init(LinkedList *list) {
    list->head = NULL;
}

/**
 * Освобождает память списка.
 */
void list_destroy(LinkedList *list) {
    Node *curr = list->head;
    while (curr != NULL) {
        Node *temp = curr;
        curr = curr->next;
        free(temp);
    }
    list->head = NULL;
}

/**
 * Проверяет, содержит ли список значение (операция чтения).
 */
int list_member(LinkedList *list, int value) {
    Node *curr = list->head;
    while (curr != NULL) {
        if (curr->data == value) {
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

/**
 * Вставляет значение в отсортированном порядке (операция записи).
 * Возвращает 1 если вставлено, 0 если уже существует.
 */
int list_insert(LinkedList *list, int value) {
    Node *curr = list->head;
    Node *prev = NULL;
    
    /* Ищем позицию для вставки */
    while (curr != NULL && curr->data < value) {
        prev = curr;
        curr = curr->next;
    }
    
    /* Значение уже существует */
    if (curr != NULL && curr->data == value) {
        return 0;
    }
    
    /* Создаём новый узел */
    Node *new_node = (Node *)malloc(sizeof(Node));
    if (new_node == NULL) {
        return 0;
    }
    new_node->data = value;
    new_node->next = curr;
    
    if (prev == NULL) {
        list->head = new_node;
    } else {
        prev->next = new_node;
    }
    
    return 1;
}

/**
 * Удаляет значение из списка (операция записи).
 * Возвращает 1 если удалено, 0 если не найдено.
 */
int list_delete(LinkedList *list, int value) {
    Node *curr = list->head;
    Node *prev = NULL;
    
    while (curr != NULL && curr->data != value) {
        prev = curr;
        curr = curr->next;
    }
    
    if (curr == NULL) {
        return 0;
    }
    
    if (prev == NULL) {
        list->head = curr->next;
    } else {
        prev->next = curr->next;
    }
    
    free(curr);
    return 1;
}

/* ============================================================
 * Тестовые структуры
 * ============================================================ */

/* Глобальные переменные для теста */
LinkedList g_list;
int g_max_value;
int g_ops_per_thread;
int g_read_percent;

/* Счётчики операций (для статистики) */
long long g_total_reads = 0;
long long g_total_inserts = 0;
long long g_total_deletes = 0;
pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Варианты rwlock для тестирования */
my_rwlock_t g_my_rwlock;
pthread_rwlock_t g_pthread_rwlock;

/* Какой тип rwlock использовать */
typedef enum { USE_MY_RWLOCK, USE_PTHREAD_RWLOCK } RwlockType;
RwlockType g_rwlock_type;

/* Функции-обёртки для работы с rwlock */
void rwlock_rdlock() {
    if (g_rwlock_type == USE_MY_RWLOCK) {
        my_rwlock_rdlock(&g_my_rwlock);
    } else {
        pthread_rwlock_rdlock(&g_pthread_rwlock);
    }
}

void rwlock_wrlock() {
    if (g_rwlock_type == USE_MY_RWLOCK) {
        my_rwlock_wrlock(&g_my_rwlock);
    } else {
        pthread_rwlock_wrlock(&g_pthread_rwlock);
    }
}

void rwlock_unlock() {
    if (g_rwlock_type == USE_MY_RWLOCK) {
        my_rwlock_unlock(&g_my_rwlock);
    } else {
        pthread_rwlock_unlock(&g_pthread_rwlock);
    }
}

/**
 * Рабочая функция потока.
 * Выполняет случайные операции со списком.
 */
void *thread_func(void *arg) {
    unsigned int seed = (unsigned int)(long)arg;
    long local_reads = 0, local_inserts = 0, local_deletes = 0;
    
    for (int i = 0; i < g_ops_per_thread; i++) {
        int op = rand_r(&seed) % 100;
        int value = rand_r(&seed) % g_max_value;
        
        if (op < g_read_percent) {
            /* Операция чтения (member) */
            rwlock_rdlock();
            list_member(&g_list, value);
            rwlock_unlock();
            local_reads++;
        } else if (op < g_read_percent + (100 - g_read_percent) / 2) {
            /* Операция вставки */
            rwlock_wrlock();
            list_insert(&g_list, value);
            rwlock_unlock();
            local_inserts++;
        } else {
            /* Операция удаления */
            rwlock_wrlock();
            list_delete(&g_list, value);
            rwlock_unlock();
            local_deletes++;
        }
    }
    
    /* Обновляем глобальную статистику */
    pthread_mutex_lock(&g_stats_mutex);
    g_total_reads += local_reads;
    g_total_inserts += local_inserts;
    g_total_deletes += local_deletes;
    pthread_mutex_unlock(&g_stats_mutex);
    
    return NULL;
}

/**
 * Запускает тест с указанным типом rwlock.
 * Возвращает время выполнения в секундах.
 */
double run_test(int nthreads, RwlockType type) {
    g_rwlock_type = type;
    
    /* Сброс статистики */
    g_total_reads = 0;
    g_total_inserts = 0;
    g_total_deletes = 0;
    
    /* Инициализация списка с начальными значениями */
    list_init(&g_list);
    for (int i = 0; i < g_max_value / 2; i += 2) {
        list_insert(&g_list, i);
    }
    
    /* Инициализация rwlock */
    if (type == USE_MY_RWLOCK) {
        my_rwlock_init(&g_my_rwlock);
    } else {
        pthread_rwlock_init(&g_pthread_rwlock, NULL);
    }
    
    /* Создание потоков */
    pthread_t *threads = (pthread_t *)malloc(nthreads * sizeof(pthread_t));
    
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    for (int i = 0; i < nthreads; i++) {
        pthread_create(&threads[i], NULL, thread_func, (void *)(long)(i + time(NULL)));
    }
    
    /* Ожидание завершения */
    for (int i = 0; i < nthreads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    double elapsed = (end.tv_sec - start.tv_sec) + 
                     (end.tv_nsec - start.tv_nsec) / 1e9;
    
    /* Очистка */
    if (type == USE_MY_RWLOCK) {
        my_rwlock_destroy(&g_my_rwlock);
    } else {
        pthread_rwlock_destroy(&g_pthread_rwlock);
    }
    
    list_destroy(&g_list);
    free(threads);
    
    return elapsed;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Использование: %s nthreads noperations read_percent\n", argv[0]);
        fprintf(stderr, "  nthreads    — число потоков\n");
        fprintf(stderr, "  noperations — общее число операций\n");
        fprintf(stderr, "  read_percent — процент операций чтения (0-100)\n");
        return 1;
    }
    
    int nthreads = atoi(argv[1]);
    int noperations = atoi(argv[2]);
    g_read_percent = atoi(argv[3]);
    
    if (nthreads <= 0 || noperations <= 0 || 
        g_read_percent < 0 || g_read_percent > 100) {
        fprintf(stderr, "Ошибка: некорректные параметры\n");
        return 1;
    }
    
    g_ops_per_thread = noperations / nthreads;
    g_max_value = noperations;  /* Диапазон значений */
    
    printf("Тестирование rwlock на односвязном списке\n");
    printf("==========================================\n");
    printf("Потоков: %d\n", nthreads);
    printf("Операций на поток: %d\n", g_ops_per_thread);
    printf("Всего операций: %d\n", g_ops_per_thread * nthreads);
    printf("Процент чтений: %d%%\n", g_read_percent);
    printf("Процент вставок: %d%%\n", (100 - g_read_percent) / 2);
    printf("Процент удалений: %d%%\n", (100 - g_read_percent) - (100 - g_read_percent) / 2);
    printf("\n");
    
    /* Прогрев */
    printf("Прогрев...\n");
    run_test(nthreads, USE_MY_RWLOCK);
    run_test(nthreads, USE_PTHREAD_RWLOCK);
    
    /* Количество запусков для усреднения */
    const int num_runs = 5;
    double my_time_total = 0.0;
    double pthread_time_total = 0.0;
    
    printf("\nЗапуск тестов (%d итераций)...\n", num_runs);
    
    for (int run = 0; run < num_runs; run++) {
        /* Тест моей реализации */
        double my_time = run_test(nthreads, USE_MY_RWLOCK);
        my_time_total += my_time;
        
        printf("Запуск %d: моя реализация = %.4f сек", run + 1, my_time);
        
        /* Тест pthread реализации */
        double pthread_time = run_test(nthreads, USE_PTHREAD_RWLOCK);
        pthread_time_total += pthread_time;
        
        printf(", pthread = %.4f сек\n", pthread_time);
    }
    
    double my_avg = my_time_total / num_runs;
    double pthread_avg = pthread_time_total / num_runs;
    
    printf("\n==========================================\n");
    printf("РЕЗУЛЬТАТЫ (среднее по %d запускам):\n", num_runs);
    printf("==========================================\n");
    printf("Моя реализация rwlock:   %.4f сек\n", my_avg);
    printf("pthread_rwlock_t:        %.4f сек\n", pthread_avg);
    printf("Отношение (my/pthread):  %.2f\n", my_avg / pthread_avg);
    
    if (my_avg < pthread_avg) {
        printf(">>> Моя реализация быстрее на %.1f%%\n", 
               (pthread_avg - my_avg) / pthread_avg * 100);
    } else {
        printf(">>> pthread быстрее на %.1f%%\n", 
               (my_avg - pthread_avg) / my_avg * 100);
    }
    
    return 0;
}
