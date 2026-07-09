#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

// [ESTRUCTURAS]
typedef struct
{
	float timeRW;
	char name[];
}redwri;

// [GLOBALES - CONSTANTES]
#define NUM_READERS 10
#define NUM_WRITERS 5
#define DB_ELEMENTS_AMOUNT 5
#define GOALS ((const int[]) {20, 50}) //la 1ra entrada son las escrituras, la 2da son las lecturas


// [GLOBALES]
int count_readers = 0;
int count_requests = 0;
int REQUESTS_GOAL = 100;
char* db_elements[DB_ELEMENTS_AMOUNT] = {"Manzana", "Platano", "Cacao", "Ñame", "Grosella"};
char* possible_changes[] = {"Coco", "Manzana", "Grosella", "Platano", "Zapote", "Cacao", "Ñame", "Guanabana", "Girasol", "Guisante"};

//  [GLOBALES - HILO]
pthread_mutex_t db_resource;
pthread_mutex_t count_read;

// [FIRMAS]
void* reader(void* arg);
void* writer(void* arg);
char* read_db(char** db);
void write_db(char** db);
void print_arr_texts(char** arr, int size);

// [FUNCIONES]
void print_arr_texts(char** arr, int size)
{
	printf("<< Elementos de la BD >>\n\n");
	for (int i = 0; i < size; i++)
		printf("{ ■ BD ID: %d; Elemento: %s}\n", i, arr[i]);
	printf("\n");
}


char* read_db(char** db)
{
	int size = DB_ELEMENTS_AMOUNT;
	//Selecciona uno al azar
	int pos = rand()%size;

	return db[pos];
}

void write_db(char** db)
{
	int size = DB_ELEMENTS_AMOUNT;
	//Selecciona uno al azar
	int pos = rand()%size;

	//Posición del elemento que lo va a reemplazar
	int sizeR = sizeof(possible_changes) / sizeof(possible_changes[0]);
	int posR = rand()%sizeR;

	printf("1.- %d\n", sizeR);
	printf("2.- %lu\n", sizeof(possible_changes));
	printf("3.- %lu\n", sizeof(possible_changes[0]));

	db[pos] = possible_changes[posR];
}



// [FUNCIONES - CONCURRENTES]
void* reader(void* arg)
{
	redwri* reader_th = (redwri*)arg;
	int wRequests = 0;
	while (true)
	{
		if (wRequests >= GOALS[0])
			break;
	}
	pthread_exit(NULL);
}


int main()
{
	srand((unsigned int)time(NULL));
	pthread_t writers[NUM_WRITERS];
	pthread_t readers[NUM_READERS];

	print_arr_texts(db_elements, DB_ELEMENTS_AMOUNT);
	char* element = malloc(sizeof(char)*500);

	for (int j = 0; j < 12; j++)
	{
		sleep(0.3);
		write_db(db_elements);
		print_arr_texts(db_elements, DB_ELEMENTS_AMOUNT);
	}

	/*
	for (int i=0; i < NUM_WRITERS; i++)
		if (pthread_create(&writers[i],NULL, writer, (void*)(intptr_t)i) != 0)
		{
			perror("No se pudo crear a un escritor\n");
			return 1;
		}

	for (int i=0; i < NUM_READERS; i++)
		if (pthread_create(&readers[i],NULL, reader, (void*)(intptr_t)i) != 0)
		{
			perror("No se pudo crear a un lector\n");
			return 1;
		}


	for (int i=0; i < NUM_WRITERS; i++)
		if (pthread_join(writers[i],NULL) != 0)
		{
			perror("No se pudo devolver el dato a un escritor\n");
			return 1;
		}

	for (int i=0; i < NUM_READERS; i++)
		if (pthread_join(&readers[i],NULL) != 0)
		{
			perror("No se pudo devolver el dato a un lector\n");
			return 1;
		}
	*/
	return 0;
}
