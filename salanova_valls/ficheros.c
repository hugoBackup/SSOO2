/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros.h"
#include <stdio.h>
#include <math.h>

/**
 * Escribe el contenido de un buffer en el inodo correspondiente con un offset y número de bytes concreto
 * Devuelve la cantidad de bytes escritos o -1 en caso de error
*/
int mi_write_f(unsigned int ninodo, const void *buf_original, unsigned int offset, unsigned int nbytes){
    struct inodo inodo;
    if(leer_inodo(ninodo,&inodo) == -1){
        fprintf(stderr,"Error al leer el inodo\n");
        return -1;
    }

    if((inodo.permisos & 2) != 2){ //No tiene permisos de escritura
        //No hay permisos de escritura
        fprintf(stderr,"Error, el inodo no tiene permisos de escritura\n");
        return -1; 
    }

    int primerBL = offset/BLOCKSIZE; //Primer bloque donde escribiremos
    int ultimoBL = (offset + nbytes- 1)/BLOCKSIZE; //ULtimo bloque que se escribirá
    
    int desp1 = offset%BLOCKSIZE; //Offset primer bloque
    int desp2 = (offset+nbytes-1)%BLOCKSIZE; //offset ultimo bloque

    char unsigned buf_bloque[BLOCKSIZE];

    int totalBytesEscritos =0;
  
 
    if(primerBL == ultimoBL){ //Caso de escritura en un único bloque
        
        mi_waitSem();
        int nbfisico = traducir_bloque_inodo(&inodo,primerBL,1); //Recogemos posicion
        mi_signalSem();

        if(bread(nbfisico, buf_bloque) == -1){ //Leemos el bloque
            fprintf(stderr, "Error lectura bloque!\n");
            return -1;
        }

        memcpy(buf_bloque+desp1,buf_original,nbytes); //Copiamos los datos

        if(bwrite(nbfisico,buf_bloque)==-1){
            fprintf(stderr, "Error al escribir el bloque!\n");
            return -1;
        }

        totalBytesEscritos = nbytes; //Hemos escrito el tamaño del buf_original
    }else{ //MAs de un bloque!
        int bytesEscribir = 0;

        for(int i = primerBL; i<=ultimoBL; i++){
            mi_waitSem();
            int nbfisico = traducir_bloque_inodo(&inodo,i,1); //indice
            mi_signalSem();

            if(bread(nbfisico, buf_bloque) == -1){ //Leemos el bloque
                fprintf(stderr, "Error lectura bloque!\n");
                return -1;
            }

            if(i == primerBL){ //Primer bloque
                bytesEscribir = BLOCKSIZE-desp1;
                memcpy(buf_bloque+desp1,buf_original,bytesEscribir);//COpiasmo datos al buffer
                if(bwrite(nbfisico,buf_bloque)==-1){
                    fprintf(stderr, "Error al escribir el bloque!\n");
                    return -1;
                }
                totalBytesEscritos += bytesEscribir;
            }else if(i == ultimoBL){ //ULtimo bloque
                bytesEscribir = desp2 + 1;
                memcpy(buf_bloque,buf_original + (nbytes - (desp2 +1)), bytesEscribir);
                if(bwrite(nbfisico,buf_bloque)==-1){
                    fprintf(stderr, "Error al escribir el bloque!\n");
                    return -1;
                }
                totalBytesEscritos += bytesEscribir;
            }else{//Bloque intermedio
                if(bwrite(nbfisico,buf_original + (BLOCKSIZE-desp1) + (i-primerBL-1)*BLOCKSIZE)==-1){
                    fprintf(stderr, "Error al escribir el bloque!\n");
                    return -1;
                }
                totalBytesEscritos += BLOCKSIZE;
            }
        }
    }

    mi_waitSem();
    //Actualizamos info del inodo
    if(escribir_inodo(ninodo, &inodo)==-1){ //Leemos el inodo
        fprintf(stderr,"Error al leer el inodo \n");
        mi_signalSem();
        return -1;
    } 

    //ACtualizamos el tamaño de bytes logico
    if(inodo.tamEnBytesLog < nbytes + offset){
        inodo.tamEnBytesLog = nbytes + offset;
        inodo.ctime = time(NULL);
    }
    inodo.mtime = time(NULL);

    //Escribimos el inodo
    if(escribir_inodo(ninodo, &inodo) == -1){
        fprintf(stderr,"Error al escribir el inodo\n");
        mi_signalSem();
        return -1;
    }
    mi_signalSem();

    return totalBytesEscritos;
 
}

/**
 * Devuelve en la variable por referencia toda la información de un inodo
 * SI es correcta la operación devuelve 0, sino -1 por algún error
*/
int mi_stat_f(unsigned int ninodo, struct STAT *p_stat){
    struct inodo inodo;
    
    if(leer_inodo(ninodo, &inodo) == -1){ //Leemos inodo
        fprintf(stderr,"Error al leer el inodo\n");
        return -1;
    }

    //Actualizamos atributos de p_stat con datos del inodo
    p_stat->tipo = inodo.tipo;
    p_stat->tamEnBytesLog = inodo.tamEnBytesLog;
    p_stat->permisos = inodo.permisos;
    p_stat->numBloquesOcupados = inodo.numBloquesOcupados;
    p_stat->nlinks = inodo.nlinks;
    p_stat->mtime = inodo.mtime;
    p_stat->ctime = inodo.ctime;
    p_stat->atime = inodo.atime;

    return 0;
}

/**
 *  Cambia los permisos de un inodo (fichero/directorio)
 * DEvuelve 0 en caso de que no haya un error, o -1 en caso de existir errores
*/
int mi_chmod_f(unsigned int ninodo, unsigned char permisos){
    struct inodo inodo;
    mi_waitSem();
    if(leer_inodo(ninodo,&inodo) == -1){ //Leemos el inodo correspondiente
        fprintf(stderr,"Error al leerr el inodo\n");
        mi_signalSem();
        return -1;
    }
    
    //ACtualizamos permisos y tiempo
    inodo.permisos = permisos;
    inodo.ctime = time(NULL);

    if(escribir_inodo(ninodo,&inodo) == -1){ //EScribimos el inodo actualizado
        fprintf(stderr,"Error al escribir el inodo\n");
        mi_signalSem();
        return -1;
    }
    mi_signalSem();

    return 0;
}

/**
 * Función que lee información de un inodo concreto y lo almacena en un buffer dado un offset y una cantidad de bytes
 * concreta
 * 
 * DEvolverá la cantidad de bytes leídos o -1 si hay algún error
*/
int mi_read_f(unsigned int ninodo, void *buf_original, unsigned int offset, unsigned int nbytes){

    struct inodo inodo;
    int leidos = 0;
    if(leer_inodo(ninodo,&inodo) == -1){
        fprintf(stderr,"Error al leer el inodo\n");
        return -1;
    }

    if((inodo.permisos & 4) != 4){ //No tiene permisos de escritura
        //No hay permisos de escritura
        fprintf(stderr,"Error, el inodo no tiene permisos de escritura\n");
        return -1; 
    }

    if(offset >= inodo.tamEnBytesLog){//LEemos una mayor cantidad de bytes
        leidos = 0;
        return leidos;
    }

    if((offset + nbytes) >= inodo.tamEnBytesLog){ //se quiere leer mas del EOF
        nbytes = inodo.tamEnBytesLog - offset; //cambiamos el tamaño de lectura
    }


    int primerBL = offset/BLOCKSIZE; //Primer bloque donde escribiremos
    int ultimoBL = (offset + nbytes- 1)/BLOCKSIZE; //ULtimo bloque que se escribirá
    
    int desp1 = offset%BLOCKSIZE; //Offset primer bloque
    int desp2 = (offset+nbytes-1)%BLOCKSIZE; //offset ultimo bloque

    int nbfisico = 0;
    char unsigned buf_bloque[BLOCKSIZE];

    int totalBytesLeidos =0;
  
 
    if(primerBL == ultimoBL){ //Caso de escritura en un único bloque
        nbfisico = traducir_bloque_inodo(&inodo,primerBL,0); //Recogemos posicion

       if(nbfisico != -1){
            if(bread(nbfisico, buf_bloque) == -1){ //Leemos el bloque
                fprintf(stderr, "Error lectura bloque!\n");
                return -1;
            }

            memcpy(buf_original,buf_bloque+desp1,nbytes); //Copiamos datos al buffer
       }

        totalBytesLeidos = nbytes; //Hemos escrito el tamaño del buf_original
    }else{ //MAs de un bloque!
        int bytesLeer = 0;

        for(int i = primerBL; i<=ultimoBL; i++){
            nbfisico = traducir_bloque_inodo(&inodo,i,0); //indice
            
            if(nbfisico != -1){
                if(bread(nbfisico, buf_bloque) == -1){ //Leemos el bloque
                    fprintf(stderr, "Error lectura bloque!\n");
                    return -1;
                }

                if(i == primerBL){ //Primer bloque
                    bytesLeer = BLOCKSIZE-desp1;
                    memcpy(buf_original, buf_bloque+desp1,bytesLeer);//COpiasmo datos al buffer
                    totalBytesLeidos += bytesLeer;
                }else if(i == ultimoBL){ //ULtimo bloque
                    bytesLeer = desp2 + 1;
                    memcpy(buf_original + (nbytes - (desp2 +1)), buf_bloque, bytesLeer);
                    totalBytesLeidos += bytesLeer;
                }else{//Bloque intermedio
                    memcpy(buf_original + (BLOCKSIZE-desp1) + (i-primerBL-1)*BLOCKSIZE,buf_bloque,BLOCKSIZE);   
                    totalBytesLeidos += BLOCKSIZE;
                }
            }else{ //EN el caso de que saltemos el bloque entero
                if(i == primerBL){
                    totalBytesLeidos += BLOCKSIZE-desp1;
                }else if (i==ultimoBL){
                    totalBytesLeidos += desp2 +1;
                }else{
                    totalBytesLeidos += BLOCKSIZE;
                }
            }
        }
    }
    mi_waitSem();
    //Actualizamos inodo
    if(leer_inodo(ninodo, &inodo) == -1){
        fprintf(stderr, "Error al leer inodo!\n");
        mi_signalSem();
        return -1;
    }

    inodo.atime = time(NULL);

    if(escribir_inodo(ninodo, &inodo) == -1){
        fprintf(stderr, "Error al escribir el inodo!\n");
        mi_signalSem();
        return -1;
    }
    mi_signalSem();
    return totalBytesLeidos;

}

/**
 * Función 
*/
int mi_truncar_f(unsigned int ninodo, unsigned int nbytes){

    struct inodo inodo;

    if(leer_inodo(ninodo, &inodo) == -1){ //Leemos el inodo correspondiente
        fprintf(stderr, "Error al leer el inodo\n");
        return -1;
    } 

    //Comprobamos que tenga permisos de escritura
    if((inodo.permisos & 2) != 2){
        fprintf(stderr, "El inodo correspondiente no tiene permisos de escritura\n");
        return -1;
    }

    if(nbytes > inodo.tamEnBytesLog){
        fprintf(stderr, "No se puede truncar mas alla del eof\n");
        return -1;
    }

    int primerBL;
    if(nbytes % BLOCKSIZE == 0){
        primerBL = nbytes/BLOCKSIZE;
    }else{
        primerBL = (nbytes/BLOCKSIZE) +1;
    }

    int bloquesLiberados = liberar_bloques_inodo(primerBL, &inodo);

    if(bloquesLiberados == -1){
        fprintf(stderr, "Error al liberar los bloques del inodo\n");
        return -1;
    }

    //Actualizamos datos del inodo
    inodo.mtime = time(NULL);
    inodo.ctime = time(NULL);
    inodo.tamEnBytesLog = nbytes;
    inodo.numBloquesOcupados -= bloquesLiberados;

    //EScribimos el inodo para actualizarlo!
    if(escribir_inodo(ninodo, &inodo) == -1){
        fprintf(stderr, "Error al escribir el inodo\n");
        return -1;
    }

    return bloquesLiberados;
}








/*

if(primerBL == ultimoBL){ //Caso donde solo escribimos un bloque

        //Leemos el bloque 
        if(bread(nbfisico, buf_bloque) == -1){
            fprintf(stderr,"Error al leer el bloque\n");
            return -1;
        }

        memcpy(buf_bloque + desp1, buf_original, nbytes);

        //Escribimos el bloque
        if(bwrite(nbfisico,buf_bloque) ==-1){
            fprintf(stderr,"Error al leer el bloque\n");
            return -1;
        }
    }else{
    }

*/

//VErsion 2

/*

 struct inodo inodo;
    if(leer_inodo(ninodo,&inodo) == -1){
        fprintf(stderr,"Error al leer el inodo\n");
        return -1;
    }

    if((inodo.permisos & 2) != 2){ //No tiene permisos de escritura
        //No hay permisos de escritura
        fprintf(stderr,"Error, el inodo no tiene permisos de escritura\n");
        return -1; 
    }

    int primerBL = offset/BLOCKSIZE; //Primer bloque donde escribiremos
    int ultimoBL = (offset + nbytes- 1)/BLOCKSIZE; //ULtimo bloque que se escribirá
    
    int desp1 = offset%BLOCKSIZE; //Offset primer bloque
    int desp2 = (offset+nbytes-1)%BLOCKSIZE; //offset ultimo bloque

    int nbfisico = 0;
    char unsigned buf_bloque[BLOCKSIZE];

    int totalBytesEscritos =0;
    int bytesEscritos = 0;
    int x = 0;
    int c = 0;

    for(int bl = primerBL; bl <= ultimoBL; bl++){
        nbfisico = traducir_bloque_inodo(&inodo, bl,1); //Numero del bloque que escribiremos
        
        //Leemos el bloque 
        if(bread(nbfisico, buf_bloque) == -1){
            fprintf(stderr,"Error al leer el bloque 2\n");
            return -1;
        }

        if(bl == primerBL){ //Primer bloque a escribir
            x = desp1;
            c = BLOCKSIZE-desp1;
        }else if (bl<ultimoBL){
            x = 0;
            c = BLOCKSIZE;
        }else{
            x = 0;
            c = nbytes-bytesEscritos;
        }

        memcpy(buf_bloque + x, buf_original + bytesEscritos,c);
        if(totalBytesEscritos += bwrite(nbfisico, buf_bloque) == -1){ //MAAAAL!
            fprintf(stderr,"Error al escribir el bloque\n");
            return -1;
        }
        //COmo hemos escrito actualizamos la cantidad de bytesEscritos
        bytesEscritos += c;
    }

    //Actualizamos info del inodo
    if(escribir_inodo(ninodo, &inodo)==-1){ //Leemos el inodo
        fprintf(stderr,"Error al leer el inodo \n");
        return -1;
    } 

    //ACtualizamos el tamaño de bytes logico
    if(inodo.tamEnBytesLog < nbytes + offset){
        inodo.tamEnBytesLog = nbytes + offset;
        inodo.ctime = time(NULL);
    }

    inodo.mtime = time(NULL);

    //Escribimos el inodo
    if(escribir_inodo(ninodo, &inodo) == -1){
        fprintf(stderr,"Error al escribir el inodo\n");
        return -1;
    }
    
    return totalBytesEscritos;



*/