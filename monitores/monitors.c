#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

// [CONSTANTES]
#define GOAL 20
#define THREADS 5
#define BUFFER_SIZE 12

// [MONITOR]
typedef struct{
	char name[40];
	float time;
}item;

typedef struct{
	int complete_tasks;

	int count;
	int bufferSize;
	item** buffer;
	int head;
	int tail;

	pthread_mutex_t buffer_mutex;
	pthread_cond_t empty;
	pthread_cond_t full;
}monitor, monitor_t;

// [FIRMAS]
void next_q(int* i, int size);
void* insert_item(void* arg);
void* remove_item(void* arg);
void init_monitor(monitor* m, int size);
void destroy_monitor(monitor* m);
item* create_item(int num);
void consume_item(item* i);
void free_items(item** is, int size);
void free_item(item* i);

// [FUNCIONES]
void init_monitor(monitor* m, int size)
{
	m->complete_tasks = 0;
	m->count = 0;
	m->head = 0;
	m->tail = 0;

	m->bufferSize = size;
	m->buffer = malloc(sizeof(item*)*size);

	if (pthread_mutex_init(&(m->buffer_mutex) , NULL) != 0)
	{
		perror("Error al iniciar el mutex\n");
		exit(EXIT_FAILURE);
	}

	if (pthread_cond_init(&(m->empty) , NULL) != 0)
	{
		perror("Error al iniciar la condición empty\n");
		exit(EXIT_FAILURE);
	}

	if (pthread_cond_init(&(m->full) , NULL) != 0)
	{
		perror("Error al iniciar la condición full\n");
		exit(EXIT_FAILURE);
	}
}

void destroy_monitor(monitor* m)
{
	if (m->buffer != NULL)
	{
		free_items(m->buffer, m->bufferSize);
		free(m->buffer);
		printf("%d\n",m->buffer == NULL? 1:0);
	}
	m->buffer = NULL;
//	free(m);
}

void free_items(item** its, int size)
{
	for (int i = 0; i < size; i++)
	{
		free_item(its[i]);
		its[i] = NULL;
	}
}

void free_item(item* i)
{
	if(i == NULL)
		return;
	free(i);
}

item* create_item(int num)
{
	item* i = malloc(sizeof(item));
	char* prefix = "Item";
	snprintf(i->name, sizeof(i->name),"%s: <%d>", prefix, num);
	i->time = rand()%2 == 0 ? 0.5: 1.3; // 1/3 el tiempo será más corto

	return i;
}

void consume_item(item* i)
{
	printf("<< Consumiendo a [%s] >>\n\n", i->name);
	sleep(i->time);
}




void next_q(int* i, int size)
{
	*i = (*i + 1)%size;
}

// [FUNCIONES - CONCURRENTES]
void* insert_item(void* arg)
{
	monitor* m = (monitor*)arg;
	float r;
	item * i;
	while(1){
		pthread_mutex_lock(&(m->buffer_mutex));
		if (m->count >= m->bufferSize - 1)//todo el buffer ocupado, esperemos a que liberen
			pthread_cond_wait(&(m->empty), &(m->buffer_mutex));

		printf("<< Creando elemento >>\n");
		i = create_item(m->complete_tasks + m->count);
		sleep(i->time);

		m->buffer[m->tail] = i;
		next_q(&(m->tail), m->bufferSize);

		m->count++;

		if(m->complete_tasks >= GOAL)
		{
			pthread_cond_signal(&(m->full));
			pthread_mutex_unlock(&(m->buffer_mutex));
			break;
		}

		pthread_cond_signal(&(m->full));
		pthread_mutex_unlock(&(m->buffer_mutex));
	}

	pthread_exit(NULL);
}

void* remove_item(void* arg)
{
	monitor* m = (monitor*)arg;
	item* i;

	while (1)
	{
		pthread_mutex_lock(&(m->buffer_mutex));
		m->complete_tasks++;
		if(m->complete_tasks >= GOAL)
		{
			pthread_cond_signal(&(m->empty));
			pthread_mutex_unlock(&(m->buffer_mutex));
			break;
		}

		if (m->count <= 0)//sin elementos en el buffer, esperemos a que creen algo
			pthread_cond_wait(&(m->full),&(m->buffer_mutex));

		printf("[Elementos consumidos: %d/%d]\n", m->complete_tasks-1,GOAL);
		i = m->buffer[m->head];
		consume_item(i);
		next_q(&(m->head), m->bufferSize);

		m->count--;


		pthread_cond_signal(&(m->empty));
		pthread_mutex_unlock(&(m->buffer_mutex));


	}

	pthread_exit(NULL);
}

int main()
{
	srand((unsigned int) time(NULL));

	monitor m;
	init_monitor(&m, BUFFER_SIZE);
	pthread_t productors[THREADS];
	pthread_t consumers[THREADS];


	for (int i = 0; i < THREADS; i++)
		if (pthread_create(&productors[i], NULL, insert_item, (void*)&m) != 0)
		{
			perror("Creación productor\n");
			return 1;
		}


	for (int i = 0; i < THREADS; i++)
		if (pthread_create(&consumers[i], NULL, remove_item, (void*)&m) != 0)
		{
			perror("Creación consumidor\n");
			return 1;
		}


	for (int i = 0; i < THREADS; i++)
		if (pthread_join(productors[i], NULL) != 0)
		{
			perror("Join productor\n");
			return 1;
		}

	for (int i = 0; i < THREADS; i++)
		if (pthread_join(consumers[i], NULL) != 0)
		{
			perror("Join consumers\n");
			return 1;
		}


	destroy_monitor(&m);
	printf("El main terminó\n");

	return 0;
}

