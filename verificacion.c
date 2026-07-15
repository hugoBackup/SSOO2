/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "verificacion.h"

int main(int argc, char *argv[]){
    //COmprobamos sintaxis
    if(argc != 3){
        fprintf(stderr, "Error de sintaxis: ./verificacion <dispositivo> <directorio simulacion>\n");
        return -1;
    }

    //MOntamos el dispositivo
    if(bmount(argv[1]) == -1){
        fprintf(stderr, "Error al montar el dispositivo\n");
        return -1;
    }

    //Calcular el numero de entradas
    struct STAT stat;
    if(mi_stat(argv[2], &stat) < 0){
        fprintf(stderr,"Error al obtener el STAT\n");
        return -1;
    }

    int numentradas = stat.tamEnBytesLog/sizeof(struct entrada); //100

    if(numentradas != NUMPROCESOS){ 
        fprintf(stderr, "No coinciden numero de entradas con numero de procesos\n");
        return -1;
    }
    
    //CRear FIchero informe.txt
    char nombreFichero[80];
    memset(nombreFichero,0,80); //Inicializamos
    strcat(nombreFichero, argv[2]);
    strcat(nombreFichero, "informe.txt");

    if(mi_creat(nombreFichero,6) < 0){ //Creamos el fichero
        fprintf(stderr,"Error al crear el fichero\n");
        return -1;
    }

    //Leemos las entradas del directorio /simul_YMDHMS
    struct entrada entradas[numentradas]; //buffer de entradas
    if(mi_read(argv[2], entradas,0,sizeof(entradas)) < 0){
        fprintf(stderr, "Error al leer las entradas\n");
        return -1;
    }   

    printf("dir_sim: %s\n", argv[2]);
    printf("numentradas: %i NUMPROCESOS: %i\n",numentradas,NUMPROCESOS);
    int escritos = 0; //bytes escritos, usado para saber donde escribir en informe.txt
    for(int i = 0; i<numentradas; i++){
        struct INFORMACION informacion;
        informacion.pid = atoi(strchr(entradas[i].nombre, '_')+1);
        informacion.nEscrituras = 0;

        char prueba[1024];
        memset(prueba, 0 ,1024);
        strcat(prueba, argv[2]); //simul_.../
        strcat(prueba, entradas[i].nombre); // proces_PID
        strcat(prueba, "/");
        strcat(prueba, "prueba.dat");

        int cant_registros_buffer_escrituras = 256;     
        struct REGISTRO buffer_escrituras [cant_registros_buffer_escrituras];
        memset(buffer_escrituras, 0, sizeof(buffer_escrituras));
        
        int offset = 0;
        //Mientras no hayamos terminado de leer el fichero
        while (mi_read(prueba, buffer_escrituras, offset, sizeof(buffer_escrituras)) > 0) {
            for(int j = 0; j<cant_registros_buffer_escrituras;j++){ //Recorremos todas las entradas
                if(informacion.pid == buffer_escrituras[j].pid){ //Escritura coincide con PID
                    
                    if(informacion.nEscrituras == 0){ //Primera escritura
                        informacion.MayorPosicion = buffer_escrituras[j];
                        informacion.MenorPosicion = buffer_escrituras[j];
                        informacion.PrimeraEscritura = buffer_escrituras[j];
                        informacion.UltimaEscritura = buffer_escrituras[j];
                    }else{ //SIguientes escrituras
                        if(buffer_escrituras[j].nRegistro > informacion.MayorPosicion.nRegistro){
                            informacion.MayorPosicion = buffer_escrituras[j];
                        }else if(buffer_escrituras[j].nRegistro < informacion.MenorPosicion.nRegistro){
                            informacion.MenorPosicion = buffer_escrituras[j];
                        }
                        
                        if(buffer_escrituras[j].nEscritura < informacion.PrimeraEscritura.nEscritura){
                            informacion.PrimeraEscritura = buffer_escrituras[j];
                        }else if (buffer_escrituras[j].nEscritura > informacion.UltimaEscritura.nEscritura) {
                            informacion.UltimaEscritura = buffer_escrituras[j];
                        }
                    }
                    informacion.nEscrituras += 1;  //Escritura verificada   
                }    
            }
            //Preparamos para la siguiente lectura
            memset(buffer_escrituras,0,sizeof(buffer_escrituras));
            offset += sizeof(buffer_escrituras);
        }//fin while

        #if DEBUGN13
            printf("[%i) %i escrituras validadas en %s]\n", i+1, informacion.nEscrituras, prueba);
        #endif

        char bufferInformacion[1024];
        memset(bufferInformacion,0,1024);

        char numero[20];
        struct tm *info;
        char tiempo[80];
        memset(numero,0,20);
        //TODOS LOS DATOS DE LA INFORMACION OBTENIDA
        
        //PID
        strcat(bufferInformacion, "PID: ");
        sprintf(numero, "%i", informacion.pid);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion,"\n");

        //Numero de escrituras
        strcat(bufferInformacion, "Numero de escrituras: ");
        memset(numero,0,20);
        sprintf(numero,"%i",informacion.nEscrituras);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\n");


        //PRIMERA ESCRITURA
        strcat(bufferInformacion, "Primera Escritura\t");
        memset(numero,0,20);
        sprintf(numero,"%i",informacion.PrimeraEscritura.nEscritura);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");

        memset(numero,0,20);
        sprintf(numero,"%i",informacion.PrimeraEscritura.nRegistro);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");
        
        info = localtime(&informacion.PrimeraEscritura.fecha); 
        memset(tiempo,0,80);
        strftime(tiempo, 80, "%a %d-%m-%Y %H:%M:%S", info);
        strcat(bufferInformacion,tiempo);
        strcat(bufferInformacion, "\n");
        

        //Ultima ESCRITURA
        strcat(bufferInformacion, "Ultima Escritura\t");
        memset(numero,0,20);
        sprintf(numero,"%i",informacion.UltimaEscritura.nEscritura);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");

        memset(numero,0,20);
        sprintf(numero,"%i",informacion.UltimaEscritura.nRegistro);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");
        
        info = localtime(&informacion.UltimaEscritura.fecha); 
        memset(tiempo,0,80);
        strftime(tiempo, 80, "%a %d-%m-%Y %H:%M:%S", info);
        strcat(bufferInformacion,tiempo);
        strcat(bufferInformacion, "\n");

        //Menor posicion
        strcat(bufferInformacion, "Menor Posicion\t\t");
        memset(numero,0,20);
        sprintf(numero,"%i",informacion.MenorPosicion.nEscritura);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");

        memset(numero,0,20);
        sprintf(numero,"%i",informacion.MenorPosicion.nRegistro);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");
        
        info = localtime(&informacion.MenorPosicion.fecha); 
        memset(tiempo,0,80);
        strftime(tiempo, 80, "%a %d-%m-%Y %H:%M:%S", info);
        strcat(bufferInformacion,tiempo);
        strcat(bufferInformacion, "\n");

        //Mayor posicion
        strcat(bufferInformacion, "Mayor Posicion\t\t");
        memset(numero,0,20);
        sprintf(numero,"%i",informacion.MayorPosicion.nEscritura);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");

        memset(numero,0,20);
        sprintf(numero,"%i",informacion.MayorPosicion.nRegistro);
        strcat(bufferInformacion, numero);
        strcat(bufferInformacion, "\t");
        
        info = localtime(&informacion.MayorPosicion.fecha); 
        memset(tiempo,0,80);
        strftime(tiempo, 80, "%a %d-%m-%Y %H:%M:%S", info);
        strcat(bufferInformacion,tiempo);
        strcat(bufferInformacion, "\n");
        strcat(bufferInformacion,"\n");

        //Escribimos la información, y actualizamos offset
        if((escritos += mi_write(nombreFichero,bufferInformacion,escritos,sizeof(bufferInformacion))) < 0){
            return -1;
        }
    }

    if(bumount() == -1){ //Desmontamos el dispositivo
        fprintf(stderr, "Error al desmontar el dispositivo\n");
        return -1;
    }
    
}