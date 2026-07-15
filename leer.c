/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros.h"

#define tambuffer 1500

int main(int argc, char *argv[])
{
    if(argc != 3){ //Comprobamos que nos pasen 3 argumentos, sino rechazamos
        fprintf(stderr, "Error de sintaxis: ./leer <nombre_dispositivo> <ninodo>\n");
        return -1;
    }

    struct inodo inodo;
    int ninodo = atoi(argv[2]); //Numero inodo
    int offset = 0;
    unsigned int buffer_texto[tambuffer]; //Buffer donde guardaremos la lectura
    int leidos = 0; //NUmero de bytes leidos
    int totalLeidos = 0; //Número total de bytes leidos


    if(bmount(argv[1]) == -1){ //Montamos el dispositivo
        fprintf(stderr,"Error al montar el dispositivo!\n");
        return -1;
    }


    memset(buffer_texto,0,sizeof(buffer_texto)); //Inicializamos el buffer
    leidos = mi_read_f(ninodo,buffer_texto,offset,tambuffer);
    
    while(leidos > 0){
        write(1,buffer_texto,leidos);
        totalLeidos += leidos;
        offset += tambuffer; //Actualizamos el offset ya que hemos leido!
        memset(buffer_texto,0,sizeof(buffer_texto)); //Limpiamos el buffer
      
        leidos = mi_read_f(ninodo,buffer_texto,offset,tambuffer); //Volvemos a leer
    }

    if(leer_inodo(ninodo, &inodo) == -1){
        fprintf(stderr,"Error al leer el inodo!\n");
        return -1;
    }

    //Imprimimos datos de lectura
    fprintf(stderr,"\n");
    fprintf(stderr, "Bytes leidos: %i\n", totalLeidos);
    fprintf(stderr,"tamEnBytesLog: %i\n", inodo.tamEnBytesLog);

    //desmontamos el dispositivo
    if(bumount() == -1){ //Montamos el dispositivo
        fprintf(stderr,"Error al desmontar el dispositivo!\n");
        return -1;
    }


    return 0;
}