/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

int main(int argc, char *argv[]){
    if(argc != 4){ //COmprobamos sintaxis
        fprintf(stderr, "Error en la sintaxis: ./mi_chmod <disco> <permisos> </ruta>\n");
        return -1;

    }


    //Montamos el dispositivo
    if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    } 

    //Comprobamos rango de permisos
    int permisos = atoi(argv[2]);
    if(permisos>7 && permisos < 0){
        fprintf(stderr, "Error en el rango de permisos: 0-7\n");
        return -1;
    }

    int error = mi_chmod(argv[3],permisos);
    if(error < 0){
        fprintf(stderr, "Error al dar permisos a un fichero o directorio\n");
        return -1;
    }


    //Desmontamos el dispositivo
    if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }

}