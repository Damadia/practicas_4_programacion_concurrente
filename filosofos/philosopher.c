#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <semaphore.h>


// [GLOBALES - CONSTANTES]
#define PHI_NUM 5
#define THINKING 0
#define HUNGRY 1
#define EATING 2
int states[phi_num];

// [GLOBALES - HILOS]
pthread_mutex_t feelings;
sem_t sem_states[PHI_NUM];

// [FIRMAS]
void next(int* i);
void prev(int* i);
void test_chopstick(int i); //Está dentro de una función recurrente
void take_chopstick(int i); //Está dentro de una función recurrente
void put_chopstick(int i); //Está dentro de una función recurrente

// [FIRMAS - RECURRENTES]
void* philosopher(void* arg);

void take_chopstick(int i)
{

}

int main(){
	pthread_t ps[PHI_NUM]; //ps por "philosophers"

	for (int i = 0; i < PHI_NUM: i++)
		if (pthread_create(&ps[i], NULL, philosopher,(void*)(intptr_t)i) != 0)
		{
			perror("Error al crear un filósofo\n");
			return 1;
		}


	for (int i = 0; i < PHI_NUM; i++)
		if (phtread_join(ps[i], NULL) != 0)
		{
			perror("Error al devolver un valor de un filósofo\n");
			return 1;
		}


	printf("[EL MAIN TERMIINÓ]\n");
	return 0;
}

