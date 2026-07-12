#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <semaphore.h>
#include <math.h>
#include <unistd.h>

// [GLOBALES - CONSTANTES]
#define PHI_NUM 5
typedef enum
{
	THINKING,
	HUNGRY,
	EATING
}p_state;

// [MONITOR]
typedef struct{
        int initial_rice;
        int current_rice; //Define cuanto arroz queda, si < 0 entonces termina el hilo

	p_state states[PHI_NUM];

	sem_t philosophers[PHI_NUM];

	pthread_mutex_t feelings;
	pthread_mutex_t rice_check;

}monitor, monitor_t;

monitor_t m;

// [FIRMAS]
void init_monitor(monitor* m, int size);
void destroy_monitor(monitor* m);

int left(int i, int size);
int right(int i, int size);

void test(int i); //Está dentro de una función recurrente
void take_chopstick(int i); //Está dentro de una función recurrente
void put_chopstick(int i); //Está dentro de una función recurrente

void eat(int i);
int think(int i);


// [FIRMAS - RECURRENTES]
void* philosopher(void* arg);


// [FUNCIONES]

void init_monitor(monitor* m, int rice)
{
	m->initial_rice = rice;
	m->current_rice = rice;

	if (pthread_mutex_init(&(m->rice_check), NULL) != 0)
	{
		perror("Error al crear el mutex que checa el arroz actual\n");
		exit(EXIT_FAILURE);
	}

	if (pthread_mutex_init(&(m->feelings), NULL) != 0)
        {
                perror("Error al iniciar el mutex que controla el cambio de estado\n");
                exit(EXIT_FAILURE);
        }

	for(int i = 0; i < PHI_NUM; i++)
	{
		m->states[i] = THINKING;

		if (sem_init(&(m->philosophers[i]),0,0) != 0)
		{
			perror("Error al iniciar el semaforo de un filósofo\n");
			exit(EXIT_FAILURE);
		}
	}
}

void destroy_monitor(monitor* m)
{
//      free(m);
}

int left(int i, int size)
{
	return (i - 1 + size) % size;
}

int right(int i, int size)
{
	return (i + 1) % size;
}

void test(int i)
{
	if (m.states[i] == HUNGRY && m.states[left(i, PHI_NUM)] != EATING && m.states[right(i, PHI_NUM)] != EATING)
	{
		m.states[i] = EATING;
		sem_post(&(m.philosophers[i]));
	}
}

void take_chopstick(int i)
{
	pthread_mutex_lock(&(m.feelings));
	m.states[i] = HUNGRY;
	test(i);
	pthread_mutex_unlock(&(m.feelings));

	sem_wait(&(m.philosophers[i]));
}

void put_chopstick(int i)
{
	pthread_mutex_lock(&(m.feelings));
	m.states[i] = THINKING;
	test(left(i, PHI_NUM));
	test(right(i, PHI_NUM));

	printf("<< Filósofo [%d] terminó de comer, va a pensar otra vez >>\n", i);
	pthread_mutex_unlock(&(m.feelings));
}

int think(int i)
{
	printf("<< Filósofo [%d] pensando... >>\n", i);
	float r = (float)(rand()%11 + 10) * 0.1 - (float)(rand()%31 + 70)*0.01 + 0.5;
	int has_hungry = rand()%2; //1 si, 0 no

	sleep(r);

	if(has_hungry == 1)
	{
		printf("<< Filósofo [%d] le dio hambre después de pensar >>\n", i);
		return 1;
	}

	printf("<< Filósofo [%d] NO le dio hambre después de pensar >>\n", i);
	return 0;
}

void eat(int i)
{
	printf("<< Filósofo [%d] comiendo... >>\n", i);

	pthread_mutex_lock(&(m.rice_check));
	if (m.current_rice <= 0)
	{
		printf("Pero ya no había arroz\n");
		pthread_mutex_unlock(&(m.rice_check));
		return;
	}
	pthread_mutex_unlock(&(m.rice_check));


	float rice_multiplier = rand()%2 == 0 ? 1.0 : rand()%2 == 0? 0.75 : 1.25; //50% 25% 25%
	int rice_ate = (int)ceil((float)(rand()%90 + 100) * rice_multiplier);

	float time_eating = rand()%2 == 0 ? ((float)(rand()%26 + 30)*0.05 - (float)(rand()%6)*0.1 - 0.85) * rice_multiplier : ((float)(rand()%11)*0.2 + 1.6) * rice_multiplier;

	sleep(time_eating);

	pthread_mutex_lock(&(m.rice_check));
	m.current_rice -= rice_ate;
	if (m.current_rice < 0)
		m.current_rice = 0;
	pthread_mutex_unlock(&(m.rice_check));
}




void* philosopher(void* arg)
{
	int i = (int)(intptr_t)arg;

	while(1)
	{
		//Condición de salida gramos de arroz  <= 0
		pthread_mutex_lock(&(m.rice_check));
		printf("Arroz en el tazón [%dg/%dg]\n",m.current_rice , m.initial_rice);
		if (m.current_rice <= 0)
		{
			pthread_mutex_unlock(&(m.rice_check));
			break;
		}
		pthread_mutex_unlock(&(m.rice_check));

		if (think(i) == 0)
			continue;

		take_chopstick(i);

		eat(i);

		put_chopstick(i);

	}
	printf("<< Filósofo [%d] se levantó de la mesa >>\n", i);
}


int main(){
	srand((unsigned int)time(NULL));

	pthread_t ps[PHI_NUM]; //ps por "philosophers"
	init_monitor(&m, 1000); //1,000 gramos de arroz


	for (int i = 0; i < PHI_NUM; i++)
		if (pthread_create(&ps[i], NULL, philosopher,(void*)(intptr_t)i) != 0)
		{
			perror("Error al crear un filósofo\n");
			return 1;
		}


	for (int i = 0; i < PHI_NUM; i++)
		if (pthread_join(ps[i], NULL) != 0)
		{
			perror("Error al devolver un valor de un filósofo\n");
			return 1;
		}


	destroy_monitor(&m);

	printf("[EL MAIN TERMINÓ]\n");
	return 0;
}

