#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

// [CONSTANTES]
#define GOAL 100

// [MONITOR]
typedef struct{
	char name[20];
	float time;
}item;

typedef struct{
	int complete_tasks;

	int count;
	int bufferSize;
	item** buffer;
	int head;
	int tail;

	pthread_t buffer_mutex;
	pthread_cond_t empty;
	pthread_cond_t full;
}monitor;

// [FIRMAS]
void next_q(int* i, int size);
void* insert(void* arg);
void* remove(void* arg);
void init_monitor(monitor* m, int size);
void destroy_monitor(monitor* m);
item* create_item();
void consume_item(item* i);

// [FUNCIONES]
void next_q(int* i, int size)
{
	*i = (*i + 1)%size;
}

// [FUNCIONES - CONCURRENTES]
void* insert(void* arg)
{
	monitor* m = (monitor*)arg;
	float r;
	item * i;
	while(m->complete_tasks < GOAL){
		pthread_mutex_lock(&(m->buffer_mutex));
		if (m->count >= m->bufferSize - 1)//todo el buffer ocupado, esperemos a que liberen
			pthread_cond_wait(&(m->empty), &(m->buffer_mutex));

		r = rand()%2 == 0 ? 0.5: 2.0; // 1/3 es más corto el tiempo será más corto
		sleep(r)
		i = create_item(m->complete_tasks);
		m->buffer[tail] = i;
		next_q(&(m->tail), &(m->bufferSize));

		m->count++;

		pthtead_cond_signal(m->full);
		pthread_mutex_unlock(m->buffer_mutex);
	}

	pthread_exit(NULL);
}

void* remove(void* arg)
{
	monitor* m = (monitor*)arg;
	item* i;

	while (m->complete_tasks < GOAL)
	{
		phtread_mutex_lock(&(m->buffer_mutex));
		if (m->count <= 0)//sin elementos en el buffer, esperemos a que creen algo
			pthread_cond_wait(&(m->full),&(m->buffer_mutex));


		i = m->buffer[head];
		cosume_item(&i);
		free(i);
		next_q(&(m->head));

		m->count--;
		m->complete_tasks++;

		pthread_cond_signal(&(m->empty));
		pthread_mutex_unlock(&(m->buffer_mutex));


	}

	pthread_exit(NULL);
}
