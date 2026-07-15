/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "directorios.h"

int main(int argc, char *argv[]){
    if(argc != 3){ //COmprobamos sintaxis
        fprintf(stderr, "Error en la sintaxis: ./mi_stat <disco> </ruta> \n");
        return -1;
    }

    //Montamos el dispositivo
    if(bmount(argv[1]) == -1){ //montamos el fichero con el nombre alojado en el argumento 1
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    } 

    struct STAT stat;
    int error = mi_stat(argv[2], &stat);
    if(error < 0){
        fprintf(stderr,"Error al recuperar el estado de una entrada");
        return -1;
    }
    
    //Imprimimos datos del stat
    struct tm *ts;
    char atime[80];
    char mtime[80];
    char ctime[80];

    ts = localtime(&stat.atime);
    strftime(atime, sizeof(atime), "%a %Y-%m-%d %H:%M:%S\n", ts);
    ts = localtime(&stat.mtime);
    strftime(mtime, sizeof(mtime), "%a %Y-%m-%d %H:%M:%S\n", ts);
    ts = localtime(&stat.ctime);
    strftime(ctime, sizeof(ctime), "%a %Y-%m-%d %H:%M:%S\n", ts);

    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error2; //Variable para recoger el error en caso de que haya

    if ((error2 = buscar_entrada(argv[2], &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
        return error;
    }
        
    //Imprimimos información del inodo
    printf("\n");
    printf("Número de inodo: %d \n",p_inodo);
    printf("tipo=%c\n", stat.tipo);
    printf("permisos=%i\n",stat.permisos);
    printf("ATIME: %s\n",atime);
    printf("MTIME: %s \n",mtime);
    printf("CTIME: %s\n",ctime);
    printf("nlinks=%i\n",stat.nlinks);
    printf("tamEnBytesLog=%i\n",stat.tamEnBytesLog);
    printf("numBloquesOcupados=%i\n", stat.numBloquesOcupados);

    //Desmontamos el dispositivo
    if(bumount() == -1){ //Desmontamos dispositivo
        fprintf(stderr, "Error al cerrar el fichero\n");
        return -1;
    }
}