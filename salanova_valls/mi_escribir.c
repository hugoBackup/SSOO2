/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

int main(int argc, char *argv[]){
    if(argc != 5){ //SIntaxis
        fprintf(stderr, "Error de sintaxis: ./mi_escribir <disco> </ruta_fichero> <texto> <offset>\n");
        return -1;
    }

    //Comprobamos que no tenga / al final
    if(argv[2][strlen(argv[2])-1] == '/'){
        fprintf(stderr,"Error se esta intentando escribir un directorio\n");
        return -1;
    }

    //Montamos el dispositivo
    if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    } 
    
    int error = mi_write(argv[2],argv[3],atoi(argv[4]),strlen(argv[3]));
    if(error < 0){
        printf("Longitud del texto: %li\n", strlen(argv[3]));
        mostrar_error_buscar_entrada(error);
        printf("Bytes escritos: 0\n");
        return -1;
    }

    printf("Longitud del texto: %li\n", strlen(argv[3]));
    printf("Bytes escritos: %i\n", error);


    //Desmontamos el dispositivo
    if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }

}