/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "simulacion.h"

int acabados = 0;
void reaper(){
  pid_t ended;
  signal(SIGCHLD, reaper);
  while ((ended=waitpid(-1, NULL, WNOHANG))>0) {
     acabados++;
  }
}

void my_sleep(unsigned msec) { //recibe tiempo en milisegundos
   struct timespec req, rem;
   int err;
   req.tv_sec = msec / 1000; //conversión a segundos
   req.tv_nsec = (msec % 1000) * 1000000; //conversión a nanosegundos
   while ((req.tv_sec != 0) || (req.tv_nsec != 0)) {
       if (nanosleep(&req, &rem) == 0) 
// rem almacena el tiempo restante si una llamada al sistema
// ha sido interrumpida por una señal
           break;
       err = errno;
       // Interrupted; continue
       if (err == EINTR) {
           req.tv_sec = rem.tv_sec;
          req.tv_nsec = rem.tv_nsec;
       }
   }
}


int main(int argc, char *argv[]){
    signal(SIGCHLD, reaper); //Asociamos el reaper al SIGCHILD
    if(argc != 2){
        fprintf(stderr, "Error de sintaxis: ./simulacion <disco>\n");
        return -1;
    } 

    if(bmount(argv[1]) == -1){ //PAdre
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    }
 
    //Creamos el directorio (Creacion nombre en la raiz)
    char directorio[80]; // simul_aaaammddhhmmss/
    strcat(directorio, "/simul_");
    time_t tiempo;
    time(&tiempo);
    struct tm ts = *localtime(&tiempo);
    char stringTiempo[50];
    strftime(stringTiempo, sizeof(stringTiempo), "%Y%m%d%H%M%S", &ts);
    strcat(directorio, stringTiempo);
    strcat(directorio, "/");

    //Creacion carpeta
    if(mi_creat(directorio, 6) < 0){
        fprintf(stderr, "Error al crear la entrada\n");
        return -1;
    }

    int pid;
    printf("*** SIMULACIÓN DE %i PROCESOS REALIZANDO CADA UNO %i ESCRITURAS ***\n", NUMPROCESOS, NUMESCRITURAS);
    for(int proceso = 1; proceso <= NUMPROCESOS; proceso++){
        pid = fork(); //Creamos otro proceso

        if(pid == 0){ //HIJO
            if(bmount(argv[1]) == -1){ //Abrir el dispositivo
                fprintf(stderr, "Error al montar el dispositivo\n");
                return -1;
            }
        
            //Creamos directorio 
            char directorioHijo[1024]; //  proceso_PID/
            strcat(directorioHijo,directorio);
            char numero[50];
            memset(numero,0,50);
            sprintf(numero,"proceso_%i",getpid());
            strcat(directorioHijo,numero);
            strcat(directorioHijo, "/");
            
            if(mi_creat(directorioHijo, 6) < 0){
                fprintf(stderr, "Error al crear el directorio hijo\n");
                return -1;
            }
            
            //Creamos fichero
            char ficheroHijo[1024];
            sprintf(ficheroHijo, "%sprueba.dat", directorioHijo);
            if(mi_creat(ficheroHijo, 6) < 0){
                fprintf(stderr, "Error al crear el directorio hijo\n");
                return -1;
            }

            srand(time(NULL)+getpid()); //Semilla de numeros aleatorios
            for(int nescritura = 1; nescritura<= NUMESCRITURAS; nescritura++){
                struct REGISTRO registro;

                //Inicializamos el registro
                registro.fecha = time(NULL);
                registro.pid = getpid();
                registro.nEscritura = nescritura;
                registro.nRegistro=rand()%REGMAX;
                if(mi_write(ficheroHijo, &registro, (registro.nRegistro*sizeof(struct REGISTRO)), sizeof(struct REGISTRO)) < 0){
                    fprintf(stderr, "Error al escribir el registro\n");
                    return -1;
                }
                #if DEBUGN12
                    fprintf(stderr, "[simulación.c → Escritura %i en %s]\n", nescritura, ficheroHijo);
                #endif
                //Esperamos 0,05s
                usleep(50000);
            }
            fprintf(stderr, "[Proceso %d: Completadas %d escrituras en %s]\n", proceso, NUMESCRITURAS, ficheroHijo);
            if(bumount() == -1){ //hijo
                fprintf(stderr, "Error al desmontar el dispositivo\n");
                return -1;
            }
            exit(0);
        
        }
        //Esperamos 0,15s
        usleep(150000);
    }   

    while(acabados<NUMPROCESOS){ //Esperamos a que todos los procesos acaben
        pause();
    }

    //DEsmonatmos el dispositivo
    if(bumount() == -1){
        fprintf(stderr, "Error al desmontar el dispositivo (padre)\n");
        return -1;
    }

}