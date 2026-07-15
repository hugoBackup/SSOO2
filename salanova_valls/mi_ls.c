/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

int main(int argc, char *argv[]){
    if(argc != 3){ //COmprobamos sintaxis
        fprintf(stderr, "Error en la sintaxis: ./mi_ls <disco> </ruta_directorio>\n");
        return -1;
    }

    //Montamos el dispositivo
    if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    } 

    char buffer[TAMBUFFER];
    
    int entradas = mi_dir(argv[2],buffer); //Total de entradas que tendrá el inodo

    if(entradas < 0 && argv[2][strlen(argv[2])-1] == '/'){
        mostrar_error_buscar_entrada(entradas);
        return -1;
    }

    if(entradas == 0 && argv[2][strlen(argv[2])-1] == '/'){//DIrectorio vacio
        printf("Total: 0\n");
    }

    if(entradas > 0){ //HAy entradas!
        if(argv[2][strlen(argv[2])-1] == '/'){
            printf("Total: %i\n",entradas);
        }
        printf("Tipo\tModo\tmTime\t\t\tTamaño\t\tNombre\n");
        printf("--------------------------------------------------------------------------\n");
        printf("%s\n", buffer); //IMpresion del buffer
    }

    //Desmontamos el dispositivo
      if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }
}