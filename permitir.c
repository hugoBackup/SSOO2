/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros.h"


int main (int argc, char *argv[]){
    if(argc != 4){ //Comprobamos sintaxis
        fprintf(stderr, "Error de sintaxis: ./permitir <nombre_dispositivo> <ninodo> <permisos>\n");
        return -1;
    }

    if(bmount(argv[1]) == -1){ //Montamos el dispositivo
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    }

    mi_chmod_f(atoi(argv[2]), atoi(argv[3])); //Cambiamos los permisos del inodo

    if(bumount() == -1){
        fprintf(stderr, "Error al desmontar el dispositivo\n");
        return -1;
    }
    
    return 0;
}