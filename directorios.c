/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#define TAMCACHE 3
#include "directorios.h"
static struct UltimaEntrada UltimaEntradaEscritura;
static struct UltimaEntrada UltimaEntradaLectura;

static struct UltimaEntrada cache[TAMCACHE];
static struct timeval cacheTiempos[TAMCACHE];



/**
 * Función que divide un camino en diferentes partes.Por ejemplo
 * camino = /dir1/dir2/fichero
 * inicial = dir1
 * tipo = d
 * final = /dir2/fichero
 * 
 * Devolverá -1 si hay algún error y 0 se todo esta correcto
*/
int extraer_camino(const char *camino, char *inicial, char *final, char *tipo){
    if(camino[0] != '/'){ //Revisamos que contenga la / inicial
       return -1;
    }
    
    char *cadena = strchr(camino+1,'/'); //Buscará a partir del segundo caracter la primera /
    
    if(cadena == NULL){ //En el caso de que no exista una segunda /
        strcpy(tipo,"f");
        strcpy(inicial, camino+1);
        strcpy(final, ""); //No existe final
    }else{ //En caso de existir copiamos el resto del camino al final, y el trozo pequeño al inicio
        strcpy(tipo,"d");
        //Copiaremos la diferencia
        strncpy(inicial, camino+1, (strlen(camino) - strlen(cadena) -1)); 
        strcpy(final,cadena);
    }

    return 0;
}

/**
 * Función que busca una enrtada determinada entre las entradas
 * del inodo correspondiente a su directorio padre
 * 
*/
int buscar_entrada(const char *camino_parcial, unsigned int *p_inodo_dir, unsigned int *p_inodo, unsigned int *p_entrada, char reservar, unsigned char permisos){

    //Variables
    struct entrada entrada;
    struct inodo inodo_dir;
    char inicial[sizeof(entrada.nombre)];
    char final[strlen(camino_parcial)];
    char tipo;
    int cant_entradas_inodo, num_entrada_inodo;
    
    memset(inicial,0,sizeof(entrada.nombre));
    memset(final,0,strlen(camino_parcial));
    memset(entrada.nombre,0,sizeof(entrada.nombre));

    //Leemos el superbloque
    struct superbloque SB;
    if(bread(posSB, &SB) == -1){
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }
    
    if(!strcmp(camino_parcial, "/")){ //Camino_parcial "/" 
        *p_inodo = SB.posInodoRaiz; //nuestra raiz siempre estará asociada al inodo 0
        *p_entrada = 0;
        return 0;
    }


    if(extraer_camino(camino_parcial,inicial,final, &tipo) == -1){
        return ERROR_CAMINO_INCORRECTO;
    }

    #if DEBUGN7
        printf("[buscar_entrada()->inicial: %s, final: %s, reservar: %i]\n",inicial,final,reservar);
    #endif
    
    //LEemos el inodo correspondiente al padre de la entrada
    if(leer_inodo(*p_inodo_dir, &inodo_dir) == -1){
        fprintf(stderr, "Error al leer el inodo\n");
        return -1;
    }

    if((inodo_dir.permisos & 4) != 4){ //Si no hay permisos de lectura
        return ERROR_PERMISO_LECTURA;
    }

    
    cant_entradas_inodo = inodo_dir.tamEnBytesLog/sizeof(struct entrada); //Número de entradas del directorio
    num_entrada_inodo = 0;

    struct entrada entradas[BLOCKSIZE/sizeof(struct entrada)];
    memset(entradas,0,BLOCKSIZE);

    if(cant_entradas_inodo > 0){
        if(mi_read_f(*p_inodo_dir,&entradas, 0,BLOCKSIZE) < 0){ //LEemos un bloque de entradas
            return -1;
        }

        while((num_entrada_inodo < cant_entradas_inodo) && (strcmp(inicial,entradas[num_entrada_inodo % ((BLOCKSIZE)/sizeof(struct entrada))].nombre))){
            num_entrada_inodo++;
            
            //Si aun nos quedan entradas y hemos finalizado el bloque, volvemos a leer
            if(num_entrada_inodo<cant_entradas_inodo && (num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))) == 0){
                
                if(mi_read_f(*p_inodo_dir,&entradas, num_entrada_inodo*sizeof(struct entrada),BLOCKSIZE) <0){
                    return -1;
                }
            }
        }
    }

    if((num_entrada_inodo == cant_entradas_inodo) && (strcmp(inicial,entradas[num_entrada_inodo % (BLOCKSIZE)/sizeof(struct entrada)].nombre) != 0) ){
        switch (reservar){
        case 0:
            return ERROR_NO_EXISTE_ENTRADA_CONSULTA;
            break;
        case 1: //MOdo Escritura
            if(inodo_dir.tipo == 'f'){
                return ERROR_NO_SE_PUEDE_CREAR_ENTRADA_EN_UN_FICHERO;
            }

            //SI es un directorio comprobar permisos de escritura
            if((inodo_dir.permisos & 2) != 2){
                return ERROR_PERMISO_ESCRITURA;
            }else{
                strcpy(entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].nombre,inicial);
                if(tipo == 'd'){
                    if(strcmp(final, "/") == 0){
                        if((entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo = reservar_inodo('d',permisos))==-1){
                            fprintf(stderr,"Error al reservar el inodo\n");
                            return -1;
                        }
                        #if DEBUGN7
                            printf("[buscar_entrada()->reservado inodo %i tipo d con permisos %c para %s]\n",entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo,permisos,inicial);
                        #endif
                    }else{
                        return ERROR_NO_EXISTE_DIRECTORIO_INTERMEDIO;
                    }
                }else{ //ES un fichero
                    if((entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo = reservar_inodo('f',permisos)) == -1){
                        fprintf(stderr, "Error al reservar el inodo\n");
                    }
                     #if DEBUGN7
                            printf("[buscar_entrada()->reservado inodo %i tipo f con permisos %c para %s]\n",entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo,permisos,inicial);
                        #endif
                }

                #if DEBUGN7
                    printf("[buscar_entrada()->creada entrada: %s, %i]\n",entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].nombre, entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo);
                #endif

                //EScribimos la entrada en el directorio padre
                if(mi_write_f(*p_inodo_dir, &entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))], num_entrada_inodo*sizeof(struct entrada),sizeof(struct entrada)) == -1){
                    if(entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo != -1){
                        if(liberar_inodo(entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo) == -1){
                            fprintf(stderr,"Error al liberar el inodo\n");
                        }
                    }
                    return -1;
                }
            }

        }
    }

    //Hemos llegado al final
    if(!strcmp(final, "") || !strcmp(final, "/")){
        if((num_entrada_inodo < cant_entradas_inodo) && (reservar == 1)){
            return ERROR_ENTRADA_YA_EXISTENTE;
        }

        *p_inodo = entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo;
        *p_entrada = num_entrada_inodo;
        return 0;
    }else{
        *p_inodo_dir = entradas[num_entrada_inodo % (BLOCKSIZE/sizeof(struct entrada))].inodo;
        return buscar_entrada(final,p_inodo_dir, p_inodo, p_entrada, reservar,permisos);
    }

    return 0;
}

/**
 * Función usada para traducir los códigos de error
*/
void mostrar_error_buscar_entrada(int error) {
   // fprintf(stderr, "Error: %d\n", error);
   switch (error) {
   case -2: fprintf(stderr, "Error: Camino incorrecto.\n"); break;
   case -3: fprintf(stderr, "Error: Permiso denegado de lectura.\n"); break;
   case -4: fprintf(stderr, "Error: No existe el archivo o el directorio.\n"); break;
   case -5: fprintf(stderr, "Error: No existe algún directorio intermedio.\n"); break;
   case -6: fprintf(stderr, "Error: Permiso denegado de escritura.\n"); break;
   case -7: fprintf(stderr, "Error: El archivo ya existe.\n"); break;
   case -8: fprintf(stderr, "Error: No es un directorio.\n"); break;
   }
}

/**
 * Función usada para crear una entrada concreta
 * Devuelve 0 si está todo correcto o -1 si ocurrió algun error
*/
int mi_creat(const char *camino, unsigned char permisos){
    mi_waitSem();
    int error; //Variable para recoger el error en caso de que haya
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    
    //Buscaremos entrada con reservar a 1 para crear la entrada
    if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 1, permisos)) < 0) {
        mostrar_error_buscar_entrada(error);
        mi_signalSem();
        return -1;
    }
    mi_signalSem();
    return 0;
}

/**
 * Función usada para listar un directorio, todos los datos los guardará
 * en el buffer. Devuelve el total de entradas.
*/
int mi_dir(const char *camino, char *buffer){
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya

    if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
        mostrar_error_buscar_entrada(error);
        return -1;
    }
  
    //Leemos el inodo correspondiente
    if(leer_inodo(p_inodo, &inodo)){
        fprintf(stderr,"Error al leer el inodo\n");
        return -1;
    }

    //Buffer de entradas
    struct entrada entradas[BLOCKSIZE/sizeof(struct entrada)];
    char tmp[80];
    char tamano[10];
    struct inodo inodoAux;
    int numeroEntradas = 0;

    if(inodo.tipo == 'd'){ //Es un directorio
        
        //Leemos el bloque de entradas
        if(mi_read_f(p_inodo, entradas,0, BLOCKSIZE) == -1){
            fprintf(stderr, "Error al leer el inodo");
            return -1;
        }

        numeroEntradas = inodo.tamEnBytesLog/sizeof(struct entrada);

        for(int i = 0; i<numeroEntradas;i++){
            
            //Leemos el inodo correspondiente a una entrada
            if(leer_inodo(entradas[i%(BLOCKSIZE/sizeof(struct entrada))].inodo, &inodoAux) == -1){
                fprintf(stderr, "Error al leer el inodo\n");
                return -1;
            }

            //MIramos su tipo
            if(inodoAux.tipo == 'd'){
                strcat(buffer, AZUL_T);
                strcat(buffer, "d");
            }else{
                strcat(buffer, VERDE_T);
                strcat(buffer, "f");
            }
            strcat(buffer, "\t");

            //Miramos permisos
            if (inodoAux.permisos & 4) strcat(buffer, "r"); else strcat(buffer, "-");
            if (inodoAux.permisos & 2) strcat(buffer, "w"); else strcat(buffer, "-");
            if (inodoAux.permisos & 1) strcat(buffer, "x\t"); else strcat(buffer, "-\t");            

            //TIempos
            struct tm *tm; //ver info: struct tm
            tm = localtime(&inodoAux.mtime);
            sprintf(tmp, "%d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min,  tm->tm_sec);
            strcat(buffer, tmp);
            strcat(buffer,"\t");

            //TAmaño
            sprintf(tamano, "%d\t\t", inodoAux.tamEnBytesLog);
            strcat(buffer, tamano);


            //Obtenemos nombre
            
            strcat(buffer,entradas[i%(BLOCKSIZE/sizeof(struct entrada))].nombre);
            strcat(buffer, "\t");

        
            //Miramos si necesitamos cargar nuesvas entradas
            if((i+1)%(BLOCKSIZE/sizeof(struct entrada)) == 0 && i+1<numeroEntradas){ //YA hemos completado las entradas del array
                if(mi_read_f(p_inodo,entradas,(i+1)*sizeof(struct entrada),BLOCKSIZE) == -1){
                    fprintf(stderr, "Error al leer el inodo\n");
                    return -1;
                }
            }
            
            strcat(buffer, "\n");
            strcat(buffer,BLANCO_T);
        }

    }else if(inodo.tipo == 'f'){//SI es un fichero 
        strcat(buffer, VERDE_T);
        
        //MIramos su tipo
        strcat(buffer, "f\t");
        
        //Miramos permisos
        if (inodo.permisos & 4) strcat(buffer, "r"); else strcat(buffer, "-");
        if (inodo.permisos & 2) strcat(buffer, "w"); else strcat(buffer, "-");
        if (inodo.permisos & 1) strcat(buffer, "x\t"); else strcat(buffer, "-\t");
        
        //TIempos
        struct tm *tm; //ver info: struct tm
        tm = localtime(&inodo.mtime);
        sprintf(tmp, "%d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min,  tm->tm_sec);
        strcat(buffer, tmp);
        strcat(buffer,"\t");
        
    
        //TAmaño
        sprintf(tamano, "%d\t\t", inodo.tamEnBytesLog);
        strcat(buffer, tamano);

       
        //Obtenemos nombre
        if(mi_read_f(p_inodo_dir,entradas,p_entrada*sizeof(struct entrada), sizeof(struct entrada)) ==-1){
            fprintf(stderr, "Error al leer el inodo\n");
        }
  
        strcat(buffer, entradas[0].nombre);
        strcat(buffer, "\n");
        strcat(buffer, BLANCO_T);
        return 1;
    }

    return numeroEntradas;

}

/**
 * Cambia los permisos de un fichero o derectorio
 * Devuelve 0 si todo es correcto o -1 si ocurrió algun error
*/
int mi_chmod(const char *camino, unsigned char permisos){   
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya

    if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, permisos)) < 0) {
        mostrar_error_buscar_entrada(error);
        return -1;
    }

    return mi_chmod_f(p_inodo,permisos);   
}

/**
 * DEvuelve en p_stat la información del inodo y 0 si es
 * correcta la ejecución o -1 si ocurrió un error
*/
int mi_stat(const char *camino, struct STAT *p_stat){
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya

    if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, p_stat->permisos)) < 0) {
        mostrar_error_buscar_entrada(error);
        return -1;
    }
    
    return mi_stat_f(p_inodo, p_stat); 

}



/**
 * Version de escritura usando como cache una única entrada (poco eficiente)
*/
int mi_write_Ultima(const char *camino, const void *buf, unsigned int offset, unsigned int nbytes){
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya
    int posVacia = 0; //Nos indicara donde guardar la entrada
    int encontrado = 0;
    int entradasNull = 0;
     if(strcmp(UltimaEntradaEscritura.camino,camino) == 0){
        p_inodo = UltimaEntradaEscritura.p_inodo;
        #if DEBUGN9
            printf(MAGENTA_T"Usada caché de escritura\n"BLANCO_T);
        #endif
    }else{

        if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
            mostrar_error_buscar_entrada(error);
            return -1;
        }
        memset(UltimaEntradaEscritura.camino,0,sizeof(UltimaEntradaEscritura.camino));
        strcpy(UltimaEntradaEscritura.camino, camino);
        UltimaEntradaEscritura.p_inodo=p_inodo;
    }

    return mi_write_f(p_inodo,buf,offset,nbytes);

}

/**
 * Version de escritura con LRU implementado en una cache
*/
int mi_write_LRU(const char *camino, const void *buf, unsigned int offset, unsigned int nbytes){
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya
    int posVacia = 0; //Nos indicara donde guardar la entrada
    int encontrado = 0;
    int entradasNull = 0;
    for(int ind = 0; ind<TAMCACHE;ind++){
        if(cache[ind].valido && strcmp(cache[ind].camino, camino) == 0){ //Hay un dato
            //Hemos encontrado la entrada
            encontrado = 1;
            //Actualizamos tiempo de la entrada en cache
            gettimeofday(&cacheTiempos[ind],NULL);
            p_inodo = cache[ind].p_inodo;
            #if DEBUGN10
                printf("[mi_write()-> Utilizamos Cache[%i]: %s]\n",ind,cache[ind].camino); 
            #endif
        }else if(!cache[ind].valido){
            posVacia=ind;
            entradasNull++;
            break;
        }
        
    }

    if(encontrado == 0){ //NO hemos encontrado la entrada
        if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
            mostrar_error_buscar_entrada(error);
            return -1;
        }

        if(entradasNull>0){ //HAy algun hueco en la cache
            cache[posVacia].p_inodo = p_inodo;
            cache[posVacia].valido = 1;
            memset(cache[posVacia].camino,0,sizeof(UltimaEntradaEscritura.camino));
            strcpy(cache[posVacia].camino, camino);
            gettimeofday(&cacheTiempos[posVacia],NULL); //Actualizar a tiempo real
            #if DEBUGN10
                printf("[mi_write()-> Reemplazamos Cache[%i]: %s]\n",posVacia,cache[posVacia].camino); 
            #endif
        }else{ //Todas las posicion estan cogidas
            //Buscando al entrada mas antigua
            
            suseconds_t milisegundos = cacheTiempos[0].tv_usec; //12
            int indice = 0;
            for(int j = 0; j<TAMCACHE;j++){
                if(cacheTiempos[j].tv_usec <milisegundos){
                    milisegundos = cacheTiempos[j].tv_usec;
                    indice = j;
                }
            }
            cache[indice].p_inodo = p_inodo;
            memset(cache[indice].camino,0,sizeof(UltimaEntradaEscritura.camino));
            strcpy(cache[indice].camino, camino);
            gettimeofday(&cacheTiempos[indice],NULL); //Actualizar a tiempo real
            cache[indice].valido = 1;
            #if DEBUGN10
              printf("[mi_write()-> Reemplazamos Cache[%i]: %s]\n",indice,cache[indice].camino); 
            #endif
        }
    }


    return mi_write_f(p_inodo,buf,offset,nbytes);

}

/**
 * EScribe un texto dentro de un fichero
 * Devuelve la cantidad de bytes escritos o -1 en caso de error
*/
int mi_write(const char *camino, const void *buf, unsigned int offset, unsigned int nbytes){
    return mi_write_LRU(camino, buf, offset, nbytes); //LRU
    //return mi_write_Ultima(camino,buf,offset,nbytes); //Solo una entrada
}

/**
 * Version de lectura con LRU implementado sobre una cache de entradas
*/
int mi_read_LRU(const char *camino, void *buf, unsigned int offset, unsigned int nbytes){
     unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya
    int posVacia = 0; //Nos indicara donde guardar la entrada
    int encontrado = 0;
    int entradasNull = 0;
    for(int ind = 0; ind<TAMCACHE;ind++){
        if(cache[ind].valido && strcmp(cache[ind].camino, camino) == 0){ //Hay un dato
            //Hemos encontrado la entrada
            encontrado = 1;
            //Actualizamos tiempo de la entrada en cache
            gettimeofday(&cacheTiempos[ind],NULL);
            p_inodo = cache[ind].p_inodo;
            #if DEBUGN10
                printf("[mi_read()-> Utilizamos Cache[%i]: %s]\n",ind,cache[ind].camino); 
            #endif
        }else if(!cache[ind].valido){
            posVacia=ind;
            entradasNull++;
            break;
        }
        
    }

    if(encontrado == 0){ //NO hemos encontrado la entrada
        if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
            mostrar_error_buscar_entrada(error);
            return -1;
        }

        if(entradasNull>0){ //HAy algun hueco en la cache
            cache[posVacia].p_inodo = p_inodo;
            cache[posVacia].valido = 1;
            memset(cache[posVacia].camino,0,sizeof(UltimaEntradaLectura.camino));
            strcpy(cache[posVacia].camino, camino);
            gettimeofday(&cacheTiempos[posVacia],NULL); //Actualizar a tiempo real
            
            #if DEBUGN10
                printf("[mi_read()-> Reemplazamos Cache[%i]: %s]\n",posVacia,cache[posVacia].camino); 
            #endif
        }else{ //Todas las posicion estan cogidas
            //Buscando al entrada mas antigua
            
            suseconds_t milisegundos = cacheTiempos[0].tv_usec; //12
            int indice = 0;
            for(int j = 0; j<TAMCACHE;j++){
                if(cacheTiempos[j].tv_usec <milisegundos){
                    milisegundos = cacheTiempos[j].tv_usec;
                    indice = j;
                }
            }
            cache[indice].p_inodo = p_inodo;
            memset(cache[indice].camino,0,sizeof(UltimaEntradaLectura.camino));
            strcpy(cache[indice].camino, camino);
            gettimeofday(&cacheTiempos[indice],NULL); //Actualizar a tiempo real
            cache[indice].valido = 1;
            
            #if DEBUGN10
                printf("[mi_read()-> Reemplazamos Cache[%i]: %s]\n",indice,cache[indice].camino); 
            #endif
        }    
    }
    return mi_read_f(p_inodo, buf, offset, nbytes); 
}

/**
 * Lectura usando como cache una única entrada (poco eficiente)
*/
int mi_read_Ultima(const char *camino, void *buf, unsigned int offset, unsigned int nbytes){
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya

    if(strcmp(UltimaEntradaLectura.camino,camino) == 0){
        p_inodo = UltimaEntradaLectura.p_inodo;
        #if DEBUGN9
            printf(MAGENTA_T"Usada caché de lectura\n"BLANCO_T);
        #endif
    }else{

        if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
            mostrar_error_buscar_entrada(error);
            return -1;
        }
        memset(UltimaEntradaLectura.camino,0,sizeof(UltimaEntradaLectura.camino));
        strcpy(UltimaEntradaLectura.camino, camino);
        UltimaEntradaLectura.p_inodo=p_inodo;
    }

    return mi_read_f(p_inodo, buf, offset, nbytes);
}

/**
 * Permite leer un fichero. Devolviendo el texto en el buffer
 * y la cantidad de bytes leidos o -1 en caso de error
*/
int mi_read(const char *camino, void *buf, unsigned int offset, unsigned int nbytes){
   return mi_read_LRU(camino,buf,offset,nbytes); //Version LRU
   //return mi_read_Ultima(camino,buf,offset,nbytes); //VErsion 1 entrada
}

/**
 * Función que enlaza un camino2 no existente con un camino1 existente
 * Devuelve 0 si todo esta correcto o -1 si hubo algun error
*/
int mi_link(const char *camino1, const char *camino2){
    mi_waitSem();
    unsigned int p_inodo_dir1 = 0; //Por simplicidad es 0
    unsigned int p_inodo1 = 0;
    unsigned int p_entrada1 = 0;
    struct inodo inodo1;
    int error1; //Variable para recoger el error en caso de que haya

    
    if ((error1 = buscar_entrada(camino1, &p_inodo_dir1, &p_inodo1, &p_entrada1, 0, 4)) < 0) {
        mostrar_error_buscar_entrada(error1);
        mi_signalSem();
        return -1;
    }
    

    //Leemos el inodo asocioado
    if(leer_inodo(p_inodo1, &inodo1) == -1){
        fprintf(stderr, "Error al leer el inodo\n");
        mi_signalSem();
        return -1;
    }

    //COmprobamos permisos de lectura
    if((inodo1.permisos & 4) != 4){
        fprintf(stderr, "Error el inodo no tiene permisos de lectura\n");
        mi_signalSem();
        return -1;
    }

    //Comprobamos que sea un fichero
    if(inodo1.tipo != 'f'){
        fprintf(stderr, "El camino 1 no es un fichero\n");
        mi_signalSem();
        return -1;
    }

    //COmprobamos que camino 2 no sea un directorio!
    if(camino2[strlen(camino2)-1] == '/'){
        fprintf(stderr, "El camino 2 es un directorio\n");
        mi_signalSem();
        return -1;
    }

    //Camino 1 existe, ahora intentamos crear el camino 2
    unsigned int p_inodo_dir2 = 0; //Por simplicidad es 0
    unsigned int p_inodo2 = 0;
    unsigned int p_entrada2 = 0;
    struct inodo inodo2;
    int error2; //Variable para recoger el error en caso de que haya

    //Creamos la entrada2
    if ((error2 = buscar_entrada(camino2, &p_inodo_dir2, &p_inodo2, &p_entrada2, 1, 6)) < 0) {
        mostrar_error_buscar_entrada(error2);
        mi_signalSem();
        return -1;
    }

    //Leemos entrada
    struct entrada entrada;
    if(mi_read_f(p_inodo_dir2, &entrada, sizeof(struct entrada) * p_entrada2,sizeof(struct entrada)) == -1){
        fprintf(stderr,"Error al leer el inodo\n");
        mi_signalSem();
        return -1;
    }

    entrada.inodo = p_inodo1; //Cambiamos inodo

    //Escribimos la entrada
    if(mi_write_f(p_inodo_dir2, &entrada, sizeof(struct entrada)*p_entrada2,sizeof(struct entrada)) == -1){
        fprintf(stderr, "Error al escribir el inodo\n");
        mi_signalSem();
        return -1;
    }

    //LIbremos el inodo de la entrada 2
    if(liberar_inodo(p_inodo2) == -1){
        fprintf(stderr, "Error al liberar el inodo\n");
        mi_signalSem();
        return -1;
    }

    //INcrementamos cantidad de nlinks de p_inodo1
    inodo1.nlinks += 1;
    inodo1.ctime = time(NULL);

    //GUardamos el inodo1
    if(escribir_inodo(p_inodo1, &inodo1) == -1){
        fprintf(stderr, "Error al escribir el inodo \n");
        mi_signalSem();
        return -1;
    }

    mi_signalSem();
    return 0;
}

/**
 * Función que elimina una entrada de un directorio, en el caso de que tenga enlaces
 * decrementa nlinks, si nlinks == 0 elimina el directorio
 * Devuleve 0 si se ha ejecutado correctamente o -1 si hubo algún error
*/
int mi_unlink(const char *camino){
    mi_waitSem();
    unsigned int p_inodo_dir = 0; //Por simplicidad es 0
    unsigned int p_inodo = 0;
    unsigned int p_entrada = 0;
    struct inodo inodo;
    int error; //Variable para recoger el error en caso de que haya

    if ((error = buscar_entrada(camino, &p_inodo_dir, &p_inodo, &p_entrada, 0, 4)) < 0) {
        mostrar_error_buscar_entrada(error);
        mi_signalSem();
        return -1;
    }

    //Leemos inodo asociado a la entrada
    if(leer_inodo(p_inodo, &inodo) == -1){
        fprintf(stderr, "Error al leer el inodo\n");
        mi_signalSem();
        return -1;
    }

    //Es un directorio pero no esta vaicio
    if(inodo.tipo == 'd' && inodo.tamEnBytesLog > 0){
        printf("El direcotorio no esta vacío\n");
        mi_signalSem();
        return 0;
    }

    struct inodo inodo_dir;
    //Leemos el padre
    if(leer_inodo(p_inodo_dir, &inodo_dir) == -1){
        fprintf(stderr, "Error al leer el inodo\n");
        mi_signalSem();
        return -1;
    }

    int numeroEntradas = inodo_dir.tamEnBytesLog/sizeof(struct entrada);

    if((numeroEntradas-1) == p_entrada){ //Eliminamos la ultima entrada
        if(mi_truncar_f(p_inodo_dir, inodo_dir.tamEnBytesLog-sizeof(struct entrada)) == -1){
            mi_signalSem();
            return -1;
        }
        inodo.nlinks -= 1; //DEcrementamos la cantidad de links
    }else{ //La entrada a eliminar no esta al final!
        struct entrada entrada;
        //Leemos la última entrada
        if(mi_read_f(p_inodo_dir,&entrada, (numeroEntradas-1)*sizeof(struct entrada), sizeof(struct entrada)) == -1){
            mi_signalSem();
            return -1;
        }
        
        //Escribimos la entrada final en la posicion de la entrada a elimniar
        if(mi_write_f(p_inodo_dir, &entrada, p_entrada*sizeof(struct entrada), sizeof(struct entrada)) == -1){
            mi_signalSem();
            return -1;
        }

        //Ahora podemos truncar el final
        if(mi_truncar_f(p_inodo_dir, inodo_dir.tamEnBytesLog - sizeof(struct entrada)) == -1){
            mi_signalSem();
            return -1;
        }

        inodo.nlinks -= 1;
    }

    if(inodo.nlinks == 0){ //Podemos liberar el inodo
        if(liberar_inodo(p_inodo) == -1){
            mi_signalSem();
            return -1;
        }
    }else{ //AUn tiene enlaces
        inodo.ctime = time(NULL);
        //Escribimos el inodo
        if(escribir_inodo(p_inodo, &inodo) == -1){
            fprintf(stderr, "Error al escribir el inodo\n");
            mi_signalSem();
            return -1;
        }
    }

    mi_signalSem();
    return 0;
}