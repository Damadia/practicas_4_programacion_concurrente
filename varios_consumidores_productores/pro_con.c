#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <math.h>

// [ESTRUCTURAS]
typedef struct{
	int num;
	float time;
	float percentAdd;
	char* id;
}package;

// [GLOBALES]
const int NUM_WORKERS = 3;
const int NUM_CONVEYOR_BELTS = 2;
const int SIZE_WAREHOUSE = 10;
package** WAREHOUSE; //El buffer
int tail = 0;
int head = 0;
float percent_complete = 0.0; //para variar un poco a lo de producir hasta x cantidad, este programa maneja una barra de porcentaje de finalización hasta el 100.0%

// [GLOBALES - HILOS]
sem_t empty, full;
pthread_mutex_t mutex_warehouse;

// [FIRMAS]
package* new_package(int id);
void free_package(package* p);
void free_arr_package(package** arr, int size);

// [FIRMAS - HILOS]
void* create_package(void* arg);
void* consume_package(void* arg);

package* new_package(int id)
{
	package* p = malloc(sizeof(package));
	int digitsAmount = (id == 0) ? 1 : (int)log10(id) + 1; //La condición inicial es porque el log(0) de cualquier base NO está definido (ese +1 en el caso contrario es porque c trunca el valor hacía abajo cuando se hace un casteo de un float a un int, e.g 0.431 es 0 y si log10(n)<1 significa que |n| < 10 por lo que al menos tiene un dígito)
	size_t buffer_size = 3 + digitsAmount + 1; 
	p->id = malloc(buffer_size);
	p->num = id;
	char suffix[] = "PCK";
	snprintf(p->id, buffer_size, "%s%d", suffix, id);

	p->percentAdd = rand()%3 + 1 < 2 ? (double)(rand()%51 + 35)*0.1 + 0.5 : (double)(rand()%201)*0.01 + 0.75; // la 1/3 de las veces tendrá un avance de porcentaje más alto
	p->time = (double)(rand()%16)*0.1 + 0.4;
	return p;
}

void free_package(package* p)
{
	free(p->id);
	free(p);
}

void free_arr_package(package** arr, int size)
{
	for (int i = 0; i < size; i++)
	{
		if (arr[i] == NULL)
			continue;
		free_package(arr[i]);
	}
}

int next_q(int pos, int size)
{
	return size % (pos+1);
}

/*
	/después de hacer uso de lo de h
	si t = h
	 bug[h] = null
*/
int pckNum = 0;
//productor
void* create_package(void* arg)
{
	int id = (int)(intptr_t)arg;
	while (true)
	{
		sem_wait(&empty);
		pthread_mutex_lock(&mutex_warehouse);
		if (percent_complete >= 100.0)
		{
			pthread_mutex_unlock(&mutex_warehouse);
			sem_post(&full);
			break;
		}

		package* p = new_package(pckNum);

		WAREHOUSE[tail] = p;
		tail = next_q(tail, SIZE_WAREHOUSE);

		printf("<< El [PRODUCTOR %d] acaba de crear el paquete [%s] >>\n", id, p->id);
		pckNum++;
		pthread_mutex_unlock(&mutex_warehouse);
		sem_post(&full);

	}
	pthread_exit(NULL);
}

//consumidor
void* consume_package(void* arg)
{
	int conId = (int)(intptr_t)arg;
	package* p;
	while(true)
	{
		sem_wait(&full);
		pthread_mutex_lock(&mutex_warehouse);
		if (percent_complete >= 100.0)
		{
			sem_post(&empty);
			pthread_mutex_unlock(&mutex_warehouse);
			break;
		}

		p = WAREHOUSE[head];
		sleep(p->time);//Transbordando en la banda tranportadora
		percent_complete += p->percentAdd;
		printf("<< El [CONSUMIDOR %d] acaba de tranportar el paquete [%s] >>\n", conId, p->id);

		printf("\n<<[PORCENTAJE DE FINALIZACIÓN]>>: %.2f\n\n", percent_complete);
		head = next_q(head, SIZE_WAREHOUSE);
		sem_post(&empty);
		pthread_mutex_unlock(&mutex_warehouse);
	}

	pthread_exit(NULL);
}

int main(){
	srand((unsigned int)time(NULL));
	pthread_t workers [NUM_WORKERS];
	pthread_t conveyor_belts [NUM_CONVEYOR_BELTS];

	WAREHOUSE = malloc(sizeof(package*) * SIZE_WAREHOUSE);


	sem_init(&empty, 0, SIZE_WAREHOUSE);
	sem_init(&full, 0, 0);
	pthread_mutex_init(&mutex_warehouse, NULL);

	//3 hilos de productores
	for (int i = 0; i <NUM_WORKERS; i++)//recuerda Svein, esa i NO ES el id de los paquetes, es de los consumidores (o productores).
		pthread_create(&workers[i], NULL, create_package, (void*)(intptr_t)i);
	//2 hilos de consumidores
	for (int i = 0; i <NUM_CONVEYOR_BELTS; i++)
		pthread_create(&conveyor_belts[i], NULL, consume_package, (void*)(intptr_t)i);


	for(int i = 0; i < NUM_WORKERS; i++)
		pthread_join(workers[i], NULL);
	for(int i = 0; i < NUM_CONVEYOR_BELTS; i++)
		pthread_join(conveyor_belts[i], NULL);

	sem_destroy(&empty);
	sem_destroy(&full);
	pthread_mutex_destroy(&mutex_warehouse);
	free_arr_package(WAREHOUSE,SIZE_WAREHOUSE);
	free(WAREHOUSE);
	printf("\((( LOS PAQUETES TERMINARON DE ENVIARSE )))\n");
	return 0;

}

