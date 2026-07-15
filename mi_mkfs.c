/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros_basico.h"


int main(int argc, char *argv[]){
    if(argc == 3){ //únicamente se admiten 2 argumentos, nombre del fichero y cantidad de bloques
        
        if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
            fprintf(stderr, "Error al montar el dispositivo\n");
            return -1;
        } 
        
        unsigned char arr[BLOCKSIZE]; //Creamos el bloque
        memset(arr,0 , BLOCKSIZE); //REllenamos de 0s el array
        
        for(int i = 0; i<atoi(argv[2]);i++){ //Escribimos tantas veces como bloques tengamos
            bwrite(i, arr); //EScribimos en el fichero
        }
        
        if(initSB(atoi(argv[2]), atoi(argv[2])/4) == -1){ //Iniciamos SB
            fprintf(stderr, "Error al generar el SB\n");
            return -1;
        }

        if(initMB() == -1){ //Iniciamos MB
            fprintf(stderr, "Error al generar el MB\n");
            return -1;
        }

        if(initAI() == -1){ //Iniciamos AI
            fprintf(stderr, "Error al generar el AI\n");
            return -1;
        }

        if(reservar_inodo('d',7) == -1){  //Reservamos el primer inodo!
            fprintf(stderr, "No se ha podido reservar inodo\n");
            return -1;
        }
        
        if( bumount() == -1){ //Desmontamos dispositivo
            fprintf(stderr, "Error al cerrar el fichero\n");
            return -1;
        }

    }else{ //En el caaso de que la sintaxi sea incorrecta
        fprintf(stderr, "La estructura debe ser: ./mi_mkfs <nombre_dispositivo> <nbloques>\n");
        return FALLO;
    }

}