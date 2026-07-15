/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

int main(int argc, char *argv[]){
    if(argc != 4){ //SIntaxis
        fprintf(stderr, "Error de sintaxis:  ./mi_link disco /ruta_fichero_original /ruta_enlace\n");
        return -1;
    }

    //Comprobamos que no tenga / al final la ruta original
    if(argv[2][strlen(argv[2])-1] == '/'){
        fprintf(stderr,"Error no es un fichero!\n");
        return -1;
    }

    //Montamos el dispositivo
    if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    } 

    int error = mi_link(argv[2],argv[3]);
    if(error<0){
        return -1;
    }

    //Desmontamos el dispositivo
    if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }


}