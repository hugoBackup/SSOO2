/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros.h"

#define sizeArray 5

int main(int argc, char *argv[])
{

    if(argc != 4){ //Comprobamos que la sintaxis sea correcta
        fprintf(stderr, "Error de sintaxis: ./escribir <nombre_dispositivo> <texto> <diferentes_inodos> \n");
        return -1;
    }

    int offset[sizeArray] = {9000,209000, 30725000, 409605000, 480000000}; //Array de offsets

    if(bmount(argv[1]) == -1){ //Montamos el dispositivo
        fprintf(stderr,"Fallo al montar el dispositivo!\n");
        return -1;
    }
    
    //Reservamos un inodo para escribir dentro de el
    int numeroInodo = reservar_inodo('f', 6);
    if(numeroInodo == -1){
        fprintf(stderr,"Error al reservar inodo\n");
        return -1;
    }

    printf("longitud texto: %li \n", strlen(argv[2]));

    for(int i = 0; i<sizeArray;i++){ //Recorremos todo el array de offset para escribir en el inodo
        printf("\n");
        printf("Número inodo reservado: %i\n", numeroInodo );
        int escritos = mi_write_f(numeroInodo,argv[2], offset[i], strlen(argv[2])); //Escribimos y recogemos la cantidad de bytes escritos
        
        if(escritos == -1){ //Error a la hora de escribir
            fprintf(stderr,"Error al escribir con mi_write_f\n");
            return -1;
        }

        //Imprimimos la cantidad de bytes escritos
        printf("Bytes totales escritos : %i\n", escritos);

        struct STAT stat; //Recogemos datos del inodo
        if(mi_stat_f(numeroInodo, &stat) == -1){
            fprintf(stderr, "Error al recibir el estado del inodo con mi_stat_f\n");
            return -1;
        }

        //Imprimimos datos del struct STAT
        printf("stat.tamEnBytesLog = %i\n", stat.tamEnBytesLog);
        printf("stat.numBloquesOcupados = %i\n", stat.numBloquesOcupados);

        //En el caso de que <diferentes_inodos> sea 1 actualizaresmo el valor
        if(atoi(argv[3]) == 1){
            numeroInodo = reservar_inodo('f',6); //Reservamos otro inodo
            if(numeroInodo == -1){
                fprintf(stderr, "Error al reservar inodo\n");
                return -1;
            }
        }


    }


    if(bumount() == -1){ //Desmontamos el dispositivo
        fprintf(stderr,"Fallo al desmontar el dispositivo!\n");
        return -1;
    }
    
    //Si hemos llegado hasta aquí es que nada ha fallado
    return 0;
}