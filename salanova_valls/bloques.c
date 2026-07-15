/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/

#include "bloques.h"
#include "semaforo_mutex_posix.h"

static int fd = 0; //Debe estar declarado ya que bumount no tiene parametros
static sem_t *mutex;
static unsigned int inside_sc = 0;

void mi_waitSem() {
   if (!inside_sc) { // inside_sc==0
       waitSem(mutex);
   }
   inside_sc++;
}


void mi_signalSem() {
   inside_sc--;
   if (!inside_sc) {
       signalSem(mutex);
   }
}


/**
 * Abre o crea el fichero con el nombre que le pasamos
 * Devuelve el puntero del fichero o -1 en caso de error
*/
int bmount(const char *camino){
    if(fd > 0){
        close(fd);
    }
    
    umask(000); //Aseguramos que se vayan a mantener los permisos al hacer el open()
    if (!mutex) { // el semáforo es único en el sistema y sólo se ha de inicializar 1 vez (padre)
        mutex = initSem(); 
        if (mutex == SEM_FAILED) {
            return -1;
        }
    }

    //Abrimos el descriptor del fichero, en caso  de que no exista se crea un fichero, y si existe lo abre 
    if((fd = open(camino, O_RDWR|O_CREAT, 0666)) == -1){ //Error
        fprintf(stderr, "Error al abrir el descriptor del fichero al montar el dispositivo\n");
        return -1; //Devolverá -1 en caso de error
    }

    return fd; //Devolvemos el descriptor de fichero
}

/**
 * Cierra el fichero anteriormente abierto
 * Devuelve 0 en caso de cierre exitoso o -1 en caso de error
*/
int bumount(){
    deleteSem(); //Desmontamos semaforo
    int cierre = close(fd); //Cierre del fichero

    if(cierre==-1){ //En caso de error devolverá -1
        fprintf(stderr, "Error al cerrar el descriptor del fichero al desmontar el dispositivo\n");
        return -1;
    }
    
    return 0;
}

/**
 * Escribe un bloque en la posición indicada
 * Devuelve el número de bytes escritos o -1 en caso de error
*/
int bwrite(unsigned int nbloque, const void *buf){
    if(lseek(fd, nbloque*BLOCKSIZE, SEEK_SET) != -1){  //Nos posicionamos en el punto concreto a escribir
        int num_bytes; //Para escribir los carácteres

        if((num_bytes =  write(fd,buf,BLOCKSIZE)) < 0){ //En caso de error, devolveremos un fallo
            fprintf(stderr, "Error al escribir el bloque\n");
            return -1;
        }
        return num_bytes; //Devolvemos la cantidad de bytes escritos
    }
    fprintf(stderr, "Error al mover puntero durante la escritura\n");
    return -1;
}

/**
 * Lee el bloque indicado
 * Devuelve el número de bytes leídos o -1 en caso de error
*/
int bread(unsigned int nbloque, void *buf){

    if(lseek(fd, nbloque*BLOCKSIZE, SEEK_SET) != -1){  //Nos posicionamos en el punto concreto a escribir
        int num_bytes; //Para leer los carácteres

        if((num_bytes = read(fd,buf,BLOCKSIZE)) <0){ //En caso de error, devolveremos un fallo
            fprintf(stderr, "Error al leer el bloque\n");
            return FALLO;

        }

        return num_bytes; //Devolvemos la cantidad de bytes leidos
    }
    fprintf(stderr, "Error al mover puntero durante la lectura\n");
    return FALLO;
}