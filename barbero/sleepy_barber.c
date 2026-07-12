#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>

// [GLOBALES - CONSTANTES]
#define CUSTOMERS_T 12
#define CHAIRS 8

typedef enum //Al final no lo use, pero me sirvió para orientarme código
{
        SLEEPING,
        AWAKE,
        CUTTING
}b_state;

// [MONITOR]
typedef struct{
        int barber_goal;
        int customer_goal[CUSTOMERS_T]; //Define cuanto arroz queda, si < 0 entonces termina el hilo
	int barber_count;
	int customer_count[CUSTOMERS_T];

	int wait_room;

        b_state state;

        sem_t barber_ready;
	sem_t cut_ready;

        pthread_mutex_t checkWR; // WR = waiting room
	pthread_mutex_t queue;

}monitor, monitor_t;

monitor_t m;

// [FIRMAS]
void init_monitor(monitor* m, int size);
void destroy_monitor(monitor* m);

// [FIRMAS - CONCURRENTES]
void* barber(void* arg);
void* customer(void* arg);


// [FUNCIONES]

void init_monitor(monitor* m, int customerGoal)
{
	for (int i = 0; i < CUSTOMERS_T; i++)
	{
	        m->customer_goal[i] = customerGoal;
		m->customer_count[i] = 0;
	}
        m->barber_goal = CUSTOMERS_T * customerGoal;
	m->barber_count = 0;
	m->wait_room = CHAIRS;

	m->state = SLEEPING;

        if (pthread_mutex_init(&(m->checkWR), NULL) != 0)
        {
                perror("Error al crear el mutex que checa la sala de espera\n");
                exit(EXIT_FAILURE);
        }

        if (pthread_mutex_init(&(m->queue), NULL) != 0)
        {
                perror("Error al crear el mutex de cola\n");
                exit(EXIT_FAILURE);
        }

        if (sem_init(&(m->cut_ready),0,0) != 0)
        {
                perror("Error al iniciar el semaforo que despierta al barbero\n");
                exit(EXIT_FAILURE);
        }

	if (sem_init(&(m->barber_ready),0,0) != 0)
        {
                perror("Error al iniciar el semaforo que llama a los clientes por su corte\n");
                exit(EXIT_FAILURE);
        }
}

void destroy_monitor(monitor* m)
{
//      free(m);
}

void* barber(void* arg)
{
	while(m.barber_count < m.barber_goal)//No hay problema de no proteger esta variable, solo el barbero la incrementa
	{
		printf("<< El barbero ha hecho %d/%d cortes >>\n\n",m.barber_count, m.barber_goal);
		sem_wait(&(m.cut_ready)); //Espera a que llegue un cliente para despertarlo, este semaforo puede aumentar hasta la cantidad de CHAIRS, y en la barbería puede haber CHAIRS + 1 clientes
		printf("<< Despertaron al barbero >>\n");

		m.state = AWAKE;

		pthread_mutex_lock(&(m.checkWR)); //Checa por la sala de espera
		m.wait_room += 1; //wait_room > chairs no puede suceder nunca (cut_ready asegura que al menos un asiento sea ocupado antes de llegar aquí)

		sem_post(&(m.barber_ready)); //Alguien tiene que tomar su turno con el babero (para evitar starvation puse un mutex de cola)
		pthread_mutex_unlock(&(m.checkWR)); //Después de que checa la sala lo libera, a lo mejor la persona que se va a cortar espacio libero justo antes de que alguien llegara

		//CORTANDO EL PELO
		m.state = CUTTING;
		printf("<< El barbero está cortando el pelo >>\n");

		float r = (float)(rand()%11)*0.1 + 1.5;
		sleep(r);

		m.barber_count += 1;
		printf("<< El barbero se fue a dormir>>\n");
		m.state = SLEEPING;
	}


	printf("El barbero ha terminado su turno\n");
	pthread_exit(NULL);
}

void* customer(void* arg)
{
	int id = (int)(intptr_t)arg;

	while(m.customer_count[id] < m.customer_goal[id])//mismo caso que con el barbero, solo id-enesimo cliente puede modificar su contador
	{
		printf("<< El cliente [%d] se ha hecho %d/%d ¿cortes? >>\n\n", id,m.customer_count[id], m.customer_goal[id]);

		pthread_mutex_lock(&(m.checkWR));
		if (m.wait_room <= 0)
		{
			//printf("Pero no habían asientos disponibles...\n"); mejor lo comento, se imprime mucho si agrego esto
			pthread_mutex_unlock(&(m.checkWR));
			continue;
		}
		printf("<< El cliente [%d] llegó a la barbería >>\n", id);

		m.wait_room -= 1;
		sem_post(&(m.cut_ready));
		pthread_mutex_unlock(&(m.checkWR));
		printf("<< El cliente [%d] tomó asiento >>\n", id);

		pthread_mutex_lock(&(m.queue)); //Protege su turno para no morir de hambre, lo hace después de tomar el asiento para que se actualice correctamete la sala de espera

		sem_wait(&(m.barber_ready));//Espera a que el barbero lo atienda

		pthread_mutex_unlock(&(m.queue));

		//CORTANDOLE EL PELO
		printf("<< El cliente [%d] se está cortando el pelo >>\n", id);

		float r = (float)(rand()%11)*0.1 + 1.8; //Tarda un poco más que el barbero
		sleep(r);

		m.customer_count[id] += 1;


	}


	printf("El cliente [%d] ha terminado todos sus cortes\n", id);
	pthread_exit(NULL);

}


int main()
{
	srand((unsigned int)time(NULL));
	pthread_t cs [CUSTOMERS_T];
	pthread_t br;

	init_monitor(&m, 3); //tres cortes por cada cliente y son 8 clientes

	for (int i = 0; i < CUSTOMERS_T; i++)
		if (pthread_create(&cs[i], NULL, customer,(void*)(intptr_t)i) != 0)
		{
			perror("Error al crear un cliente\n");
			return 1;
		}

	if (pthread_create(&br, NULL, barber, NULL) != 0)
	{
		perror("Error al crear al barbero\n");
		return 1;
	}



	for (int i = 0; i < CUSTOMERS_T; i++)
		if (pthread_join(cs[i], NULL) != 0)
		{
			perror("Error en el join de un cliente\n");
			return 1;
		}

	if (pthread_join(br, NULL) != 0)
	{
		perror("Error en el join del barbero\n");
		return 1;
	}


	destroy_monitor(&m);

	printf("El [MAIN] terminó\n");
	return 0;
}
