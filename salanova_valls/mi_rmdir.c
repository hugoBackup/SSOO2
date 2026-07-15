/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

int main(int argc, char *argv[]){
    if(argc != 3){ //SIntaxis
        fprintf(stderr, "Error de sintaxis:  ./mi_rm disco /ruta\n");
        return -1;
    }

    if(argv[2][strlen(argv[2])-1] == '/' && strlen(argv[2]) == 1){ //Es el direcotrio raiz
        fprintf(stderr,"No se pede eliminar directorio raiz\n");
        return -1;
    }

    //Solo se permite borrar ficheros
    if(argv[2][strlen(argv[2])-1] != '/'){
        fprintf(stderr,"mi_rm solo borra directorios, se esta intentando borrar un fichero\n");
        return -1;
    }

    //Montamos el dispositivo
    if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    } 

    int error = mi_unlink(argv[2]);
    if(error<0){
        return -1;
    }


     //Desmontamos el dispositivo
    if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }
}