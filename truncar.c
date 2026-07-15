/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros.h"


int main(int argc, char *argv[]){

    //Validamos sintaxis
    if(argc != 4){
        fprintf(stderr,"Error de sintaxis: ./truncar <nombre_dispositivo> <ninodo> <nbytes>\n");
        return -1;
    }

    if(bmount(argv[1]) == -1){ //montamos dispositivo
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    }

    //Si es 0 liberamos el inodo
    if(atoi(argv[3]) == 0){
        liberar_inodo(atoi(argv[2]));
    }else{ //Sino truncamos
        mi_truncar_f(atoi(argv[2]), atoi(argv[3]));
    }

    struct STAT stat; //Obtenemos datos del inodo modificado
    if(mi_stat_f(atoi(argv[2]), &stat) == -1){
        fprintf(stderr, "Error al recibir el estado del inodo con mi_stat_f\n");
        return -1;
    }

    //Imprimimos datos del struct STAT
    printf("stat.tamEnBytesLog = %i\n", stat.tamEnBytesLog);
    printf("stat.numBloquesOcupados = %i\n", stat.numBloquesOcupados);
    
    //VAriables necesarias para obtener fechas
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
        
    //Imprimimos información del inodo
    printf("\n");
    printf("Datos inodo: %d \n", atoi(argv[2]));
    printf("tipo=%c\n", stat.tipo);
    printf("permisos=%i\n",stat.permisos);
    printf("ATIME: %s\n",atime);
    printf("MTIME: %s \n",mtime);
    printf("CTIME: %s\n",ctime);
    printf("nlinks=%i\n",stat.nlinks);
    printf("tamEnBytesLog=%i\n",stat.tamEnBytesLog);
    printf("numBloquesOcupados=%i\n", stat.numBloquesOcupados);


    if(bumount() == -1){ //Desmontamos el dispositivo
        fprintf(stderr, "Error al desmontar el dispositivo\n");
        return -1;
    }

    return 0;
}