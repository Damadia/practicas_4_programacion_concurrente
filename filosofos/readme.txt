Hola profa, tiene que añadir de la bandera de <math.h> "-lm" para que el programa funcione:

gcc philosopher.c -o filosofos -pthread -lm
