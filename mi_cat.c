/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

#define tambuffer 1500

int main(int argc, char *argv[]){
    if(argc != 3){ //SIntaxis
        fprintf(stderr, "Error de sintaxis: ./mi_cat <disco> </ruta_fichero>\n");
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
    int offset = 0;
    unsigned int buffer_texto[tambuffer]; //Buffer donde guardaremos la lectura
    int leidos = 0; //NUmero de bytes leidos
    int totalLeidos = 0; //Número total de bytes leidos 
    
    memset(buffer_texto,0,sizeof(buffer_texto)); //Inicializamos el buffer
    leidos = mi_read(argv[2],buffer_texto,offset,tambuffer);
    
    while(leidos > 0){ //Mientras hayan datos escritos
        write(1,buffer_texto,leidos);
        totalLeidos += leidos;
        offset += tambuffer; //Actualizamos el offset ya que hemos leido!
        memset(buffer_texto,0,sizeof(buffer_texto)); //Limpiamos el buffer
      
        leidos = mi_read(argv[2],buffer_texto,offset,tambuffer); //Volvemos a leer
    }

    if(leidos < 0){ //EN caso de que se haya salido por algun error
        mostrar_error_buscar_entrada(leidos);
        return -1;
    }

    fprintf(stderr,"\n");
    fprintf(stderr,"Total leido : %i\n",totalLeidos);
    
    
    //Desmontamos el dispositivo
    if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }

}