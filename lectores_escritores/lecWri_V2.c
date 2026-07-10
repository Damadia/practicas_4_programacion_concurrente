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
	char name[50];
}redwri;

// [GLOBALES - CONSTANTES]
#define NUM_READERS 10
#define NUM_WRITERS 5
#define DB_ELEMENTS_AMOUNT 5
#define GOALS ((const int[]) {10, 22}) //la 1ra entrada son las escrituras, la 2da son las lecturas


// [GLOBALES]
int count_readers = 0;
int count_writers = 0; //V2
char* db_elements[DB_ELEMENTS_AMOUNT] = {"Manzana", "Platano", "Cacao", "Ñame", "Grosella"};
char* possible_changes[] = {"Coco", "Manzana", "Grosella", "Platano", "Zapote", "Cacao", "Ñame", "Guanabana", "Girasol", "Guisante"};
int wRequests = 0, rRequests = 0;


//  [GLOBALES - HILO]
pthread_mutex_t db_resource;
pthread_mutex_t count_read_m;
pthread_mutex_t count_write_m; //V2
pthread_mutex_t read_try; //V2
pthread_barrier_t bar_readers;
pthread_barrier_t bar_writers;

// [FIRMAS]
void* reader(void* arg);
void* writer(void* arg);
char* read_db(char** db);
void write_db(char** db);
void print_arr_texts(char** arr, int size);
redwri* create_redwri(char* name);
void free_redwri(redwri* rw);

// [FUNCIONES]
redwri* create_redwri(char* name)
{
	redwri* rw = malloc(sizeof(redwri));
	snprintf(rw->name, sizeof(rw->name), "%s", name);
	rw->timeRW = rand()%2 == 0 ? 1.2 : 1.7; //50% de que sea un escritor/lector lento
	return rw;
}

void free_redwri(redwri* rw)
{
	free(rw);
}

void print_arr_texts(char** arr, int size)
{
	printf("|| Elementos de la BD ||\n\n");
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

	db[pos] = possible_changes[posR];
}



// [FUNCIONES - CONCURRENTES]
void* writer(void* arg)
{
	redwri* writer_th = (redwri*)arg;
	int r;
	while (1)
	{
		pthread_mutex_lock(&count_write_m);//.V2
		if (wRequests >= GOALS[0])
		{
			pthread_mutex_unlock(&count_write_m);//.V2
			break;
		}
		wRequests++;
		count_writers++;//.V2
		if (count_writers == 1)//Primer lector en llegar //.V2
			pthread_mutex_lock(&read_try);//.V2

		pthread_mutex_unlock(&count_write_m);//.V2

		pthread_mutex_lock(&db_resource);

		//ESCRIBIR
		printf("Peticiones de [ESCRITURA] hechas %d/%d\n", wRequests, GOALS[0]);

		printf("<< El escritor %s está escribiendo >>\n", writer_th->name);
		sleep(writer_th->timeRW);

		printf(" == BD [antes] de la escritura ==\n");
		print_arr_texts(db_elements, DB_ELEMENTS_AMOUNT);
		write_db(db_elements);
		printf(" == BD [después] de la escritura ==\n");
		print_arr_texts(db_elements, DB_ELEMENTS_AMOUNT);

		pthread_mutex_unlock(&db_resource);

		pthread_mutex_lock(&count_write_m); //.V2
		count_writers--;//.V2
		if (count_writers == 0)// Último en salir //.V2
			pthread_mutex_unlock(&read_try); //.V2
		pthread_mutex_unlock(&count_write_m); //.V2
	}

	int res = pthread_barrier_wait(&bar_writers);
	if (res == PTHREAD_BARRIER_SERIAL_THREAD)
		printf("Los escritores terminaron su labor\n");

	pthread_exit(NULL);
}


void* reader(void* arg)
{
	redwri* reader_th = (redwri*)arg;
	int r;

	while(1)
	{

		pthread_mutex_lock(&read_try);
		pthread_mutex_lock(&count_read_m);

		count_readers++;

		if (count_readers == 1)//entró el primero
			pthread_mutex_lock(&db_resource);

		pthread_mutex_unlock(&count_read_m);
		pthread_mutex_unlock(&read_try);

		// LEER
		printf("<< El lector %s está leyendo >>\n", reader_th->name);
		sleep(reader_th->timeRW);
		r = rand()%4 == 0? 0 : 1; // 1/4 de las veces falla

		if (r == 0)
		{
			printf("Pero falló...\n");

			pthread_mutex_lock(&count_read_m);
			count_readers--;
			if (count_readers == 0)//fue el último
				pthread_mutex_unlock(&db_resource);
			pthread_mutex_unlock(&count_read_m);
			continue;
		}

		print_arr_texts(db_elements, DB_ELEMENTS_AMOUNT);
		printf("Dato leído: [%s]\n", read_db(db_elements));

		pthread_mutex_lock(&count_read_m);
		count_readers--;
		rRequests++;

		if(rRequests > GOALS[1])
		{
			pthread_mutex_unlock(&count_read_m);
			break;
		}

		printf("Peticiones de [LECTURA] hechas %d/%d\n", rRequests, GOALS[1]);

		if (count_readers == 0)//fue el último
			pthread_mutex_unlock(&db_resource);
		pthread_mutex_unlock(&count_read_m);
	}

	int res = pthread_barrier_wait(&bar_readers);
	if (res == PTHREAD_BARRIER_SERIAL_THREAD)
		printf("Los lectores terminaron su labor\n");
	pthread_exit(NULL);
}


int main()
{
	srand((unsigned int)time(NULL));
	pthread_t writers[NUM_WRITERS];
	pthread_t readers[NUM_READERS];

	print_arr_texts(db_elements, DB_ELEMENTS_AMOUNT);

	redwri** wArr = malloc(sizeof(redwri*)*NUM_WRITERS);
	redwri** rArr = malloc(sizeof(redwri*)*NUM_READERS);

	pthread_barrier_init(&bar_writers,0,NUM_WRITERS);
	pthread_barrier_init(&bar_readers,0,NUM_READERS);

	char nameRPrefix[50] = "Lector";
	char nameWPrefix[50] = "Escritor";
	char nm[51];

	for (int i=0; i < NUM_WRITERS; i++)
	{
		snprintf(nm, sizeof(nm), "%s <%d>", nameWPrefix,i);
		wArr[i] = create_redwri(nm);
		if (pthread_create(&writers[i],NULL, writer, wArr[i]) != 0)
		{
			perror("No se pudo crear a un escritor\n");
			return 1;
		}

	}

	for (int i=0; i < NUM_READERS; i++)
	{
		snprintf(nm, sizeof(nm), "%s <%d>", nameRPrefix,i);
		rArr[i] = create_redwri(nm);
		if (pthread_create(&readers[i],NULL, reader, rArr[i]) != 0)
		{
			perror("No se pudo crear a un lector\n");
			return 1;
		}
	}


	for (int i=0; i < NUM_WRITERS; i++)
		if (pthread_join(writers[i],NULL) != 0)
		{
			perror("No se pudo devolver el dato a un escritor\n");
			return 1;
		}

	for (int i=0; i < NUM_READERS; i++)
		if (pthread_join(readers[i],NULL) != 0)
		{
			perror("No se pudo devolver el dato a un lector\n");
			return 1;
		}

	for (int i = 0; i < NUM_READERS; i++)
		free_redwri(rArr[i]);
	for (int i = 0; i < NUM_WRITERS; i++)
		free_redwri(wArr[i]);
	free(rArr);
	free(wArr);

	pthread_barrier_destroy(&bar_writers);
	pthread_barrier_destroy(&bar_readers);
	return 0;
}
