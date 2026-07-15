/*
    AUTORES : Hugo Valls Sabater y Daniel Salanova Dmitriyev 
    GRUPO : 2
*/
#include "ficheros_basico.h"
#include <stdio.h>
#include <math.h>
#define DEBUGN3 1
#define VERDE_T "\x1b[32m"
#define AMARILLO_T "\x1b[33m"
#define BLANCO_T "\x1b[97m"

double pow(double __x, double __y); 

/**
 * Calcula el tamaño de bloques necesarios para el mapa de bits
 * Devuelve el tamaño del mapa de bits
 */
int tamMB(unsigned int nbloques){

    int total = (nbloques / 8) / BLOCKSIZE;
    
    if ((nbloques / 8) % BLOCKSIZE != 0){
        total++;
    }

    return total;
}

/**
 * Calcula el tamaño en bloques del array de inodos
 * Devuelve el tamaño del array de inodos
 */
int tamAI(unsigned int ninodos){
    
    int total = (ninodos * INODOSIZE) / BLOCKSIZE;
    
    if ((ninodos * INODOSIZE) % BLOCKSIZE != 0){
        total++;
    }

    return total;
}

/**
 * Inicialización del super bloque
 * Devuelve 0 en caso de ejecución correcta y -1 si ha habido un error
 */
int initSB(unsigned int nbloques, unsigned int ninodos)
{
    struct superbloque SB;

    SB.posPrimerBloqueMB = posSB + tamSB; // posSB = 0, tamSB = 1

    SB.posUltimoBloqueMB = SB.posPrimerBloqueMB + tamMB(nbloques) - 1; // posicion del ultimo bloque del mapa de bits

    SB.posPrimerBloqueAI = SB.posUltimoBloqueMB + 1; // primera pos del array de inodos

    SB.posUltimoBloqueAI = SB.posPrimerBloqueAI + tamAI(ninodos) - 1; // ultima pos del array de inodos

    SB.posPrimerBloqueDatos = SB.posUltimoBloqueAI + 1; // PRimera pos del array de datos

    SB.posUltimoBloqueDatos = nbloques - 1; // pos del ultimo bloque de datos

    SB.posInodoRaiz = 0; // pos del inodo del directorio raiz del array de inodos

    SB.posPrimerInodoLibre = 0; // pos del primero inodo libre

    SB.cantBloquesLibres = nbloques; // total bloques libres

    SB.cantInodosLibres = ninodos; // total inodos libres

    SB.totBloques = nbloques; // total de bloques

    SB.totInodos = ninodos; // Total inodos

    // Procedemos a escribir el bloque dentro del fichero
    if (bwrite(posSB, &SB) == -1){
        fprintf(stderr, "Error al inicializara el superbloque\n");
        return -1; // Escrito con éxito el bloque
    }

    return 0;
};

/*
    INicializacion del mapa de bits
    Devuelve 0 si se ejecutó correctamente o -1 si hubo algún error
*/
int initMB(){

    struct superbloque SB;
    unsigned char bufferMB[BLOCKSIZE];
    if (bread(posSB, &SB) == -1){ // Leemos el superbloque
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    int totalBloquesMB = tamSB + tamMB(SB.totBloques) + tamAI(SB.totInodos);
    int indice = 0;
    for (; indice < (totalBloquesMB / 8); indice++){
        bufferMB[indice] = 255;
    }

    int resto = totalBloquesMB % 8; //Para el ultimo bloque, que puede no ser exacto
    if (resto > 0){
        int num = 0;
        int potencia = 7;
        for (int j = 0; j < resto; j++){
            num += pow(2, potencia);
            potencia--;
        }
        bufferMB[indice++] = num;
        totalBloquesMB++;
    }

    for (; indice < BLOCKSIZE; indice++){// El resto todos a 0
        bufferMB[indice] = 0;
    }

    // EScribimos bufferMB en la posicion correspondiente
    if (bwrite(SB.posPrimerBloqueMB, bufferMB) == -1){
        fprintf(stderr, "error al escribir el bloque del mapa de bits\n");
        return -1;
    }

    SB.cantBloquesLibres -= (totalBloquesMB - 1);

    if (bwrite(posSB, &SB) == -1){
        fprintf(stderr, "Error al escribir el superbloque\n");
        return -1;
    }

    return 0;
}

/**
 * Inicializa el array de inodos
 * Devuelve 0 en caso correcto y -1 si hay algún error
*/
int initAI(){
    struct superbloque SB;
    struct inodo inodos[BLOCKSIZE / INODOSIZE];
    if (bread(posSB, &SB) == -1){ // LEemos SB
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    int contInodos = SB.posPrimerInodoLibre + 1;  //si hemos inicializado SB.posPrimerInodoLibre = 0
    for (int i = SB.posPrimerBloqueAI; i <= SB.posUltimoBloqueAI; i++){ //para cada bloque del AI
        // Leer bloque 

        for (int j = 0; j < BLOCKSIZE / INODOSIZE; j++){  //para cada inodo del AI
            inodos[j].tipo = 'l';  //libre
            if (contInodos < SB.totInodos){ //si no hemos llegado al último inodo
                inodos[j].punterosDirectos[0] = contInodos;  //enlazamos con el siguiente
                contInodos++;
            }
            else{ //hemos llegado al último inodo
                inodos[j].punterosDirectos[0] = UINT_MAX;
                break;
            }
        }

        if (bwrite(i, &inodos) == -1){
            fprintf(stderr, "Error al escribir al inicializar el array de inodos\n");
            return -1;
        }
    }

    return 0;
};

/**
 * Escribimos a 1 o 0 el bit correspondiente de un bloque en el mapa de bits
 * Devolveremos 0 si hizo correctamente o -1 si hubo un error
 */
int escribir_bit(unsigned int nbloque, unsigned int bit){

    struct superbloque SB;
    if (bread(posSB, &SB) == -1){ // Leemos el superbloque
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    int posbyte = nbloque / 8; // byte que hay que modificar
    int posbit = nbloque % 8;  // bit del byte anterior a modificar

    int nbloqueMB = posbyte / BLOCKSIZE;               // dentro del mapa de bits que posicion es
    int nbloqueabs = SB.posPrimerBloqueMB + nbloqueMB; // Posicion absoluta!

    unsigned char bufferMB[BLOCKSIZE];
    if (bread(nbloqueabs, &bufferMB) == -1){ // Lemos el bloque
        fprintf(stderr, "Error al leer un bloque\n");
        return -1;
    }

    posbyte = posbyte % BLOCKSIZE;
    unsigned char mascara = 128; // 10000000
    mascara >>= posbit;

    if (bit == 0){
        bufferMB[posbyte] &= ~mascara;
    }else{
        bufferMB[posbyte] |= mascara;
    }

    // escribimos de vuelta el bloque en el mapa de bits
    if (bwrite(nbloqueabs, bufferMB) == -1){
        fprintf(stderr, "Error al escribir el bloque actualizado\n");
        return -1;
    }

    return 0;
}


/**
 * Función que lee un bit del MB
 * Devolverá el valor del bit leido o -1 en caso de error
*/
char leer_bit(unsigned int nbloque)
{
    struct superbloque SB;
    if (bread(posSB, &SB) == -1){ // Leemos el superbloque
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    int posbyte = nbloque / 8; // byte que hay que modificar
    int posbit = nbloque % 8;  // bit del byte anterior a modificar

    int nbloqueMB = posbyte / BLOCKSIZE;               // dentro del mapa de bits que posicion es
    int nbloqueabs = SB.posPrimerBloqueMB + nbloqueMB; // Posicion absoluta!

    unsigned char bufferMB[BLOCKSIZE];
    if (bread(nbloqueabs, bufferMB) == -1){ // Lemos el bloque
        fprintf(stderr, "Error al leer un bloque\n");
        return -1;
    }

    posbyte = posbyte % BLOCKSIZE;

    unsigned char mascara = 128;  // 10000000
    mascara >>= posbit;           // desplazamiento de bits a la derecha, los que indique posbit
    mascara &= bufferMB[posbyte]; // operador AND para bits
    mascara >>= (7 - posbit);     // desplazamiento de bits a la derecha

    #if DEBUGN3
        printf("[leer_bit(%i)]->posbyte: %i, posbit: %i, nbloqueMB: %i, nbloqueabs: %i\n", nbloque, posbyte, posbit, nbloqueMB, nbloqueabs);
    #endif

    return mascara;
}

/**
 * Función que reverva un bloque en el MB y devuelve su posicion
 * En caso de error devuelve -1
*/
int reservar_bloque(){

    struct superbloque SB;
    if (bread(posSB, &SB) == -1){ // Leemos el superbloque
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    if (SB.cantBloquesLibres > 0){ // Si existen bloques libres buscaremos
        int nbloqueMB = SB.posPrimerBloqueMB;
        int encontrado = 0;
        unsigned char bufferMB[BLOCKSIZE];

        //Biffer auxiliar para comparaciones
        unsigned char bufferAux[BLOCKSIZE];
        memset(bufferAux, 255, BLOCKSIZE); // ponemos a 1's el buffer auxiliar
       
        while (!encontrado){
            if (bread(nbloqueMB, bufferMB) == -1){ // Leemos el bloque
                fprintf(stderr, "Error al leer un bloque\n");
                return -1;
            }

            if (memcmp(bufferMB, bufferAux, BLOCKSIZE) != 0){
                encontrado = 1;
            }else {
                nbloqueMB++; // Avanzamos
            }
        }

        // Tenemos el bloque con el 0, ahora hay que encontrar su pos
        int posbyte = 0;
        for (; posbyte < BLOCKSIZE; posbyte++){
            if (bufferMB[posbyte] != 255){
                break;
            }
        }

        // Conocemos la posbyte que contiene un 0, ahora buscamos su posbit
        unsigned char mascara = 128;
        int posbit = 0;
        while (bufferMB[posbyte] & mascara){ // operador AND para bits
            bufferMB[posbyte] <<= 1; // desplazamiento de bits a la izquierda
            posbit++;
        }

        int nbloque = ((nbloqueMB - SB.posPrimerBloqueMB) * BLOCKSIZE + posbyte) * 8 + posbit;

        // reservamos el bloque en el mapa de bits
        if (escribir_bit(nbloque, 1) == -1){
            fprintf(stderr, "Error al escribir un bit en el bloque\n");
            return -1;
        }

        SB.cantBloquesLibres -= 1; // decrementamos cantidad de bloques libres
        if (bwrite(posSB, &SB) == -1){ // Guardamos el superbloque
            fprintf(stderr, "Error al escribir el superbloque\n");
            return -1;
        }

        memset(bufferAux, 0, BLOCKSIZE); // ponemos a 0 el auxiliar
        
        // limpiamos la posicion de memoria del bloque reservado
        if (bwrite(nbloque + SB.posPrimerBloqueDatos - 1, bufferAux) == -1){
            return -1;
        }

        return nbloque; //Bloque reservado
    } else {
        fprintf(stderr, "Error al reservar espacio\n");
        return -1;
    }
}

/**
 * Función qu libera un bloque
 * Devuelve el número del bloque liberado, en caso de error devuelve -1
*/
int liberar_bloque(unsigned int nbloque){
    struct superbloque SB;
    if (bread(posSB, &SB) == -1){ // leemos el superbloque
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    if (escribir_bit(nbloque, 0) == -1){ // ponemos a 0 el bloque
        fprintf(stderr, "Error al escribir un bit en el mapa de bits\n");
        return -1;
    }

    SB.cantBloquesLibres += 1; //Actualizamos la cantidad de bloques libres

    if (bwrite(posSB, &SB) == -1){ // escribimos el superbloque para actualizar los cambios
        fprintf(stderr, "Error al escribir el superbloque\n");
        return -1;
    }
    return nbloque;
}

/**
 * Lee un inodo de AI para volcarlo en el inodo pasado por referencia
 * Devolverá en el inodo pasado por referencia el inodo leído o -1 en caso de rror
*/
int escribir_inodo(unsigned int ninodo, struct inodo *inodo){
    //Leemos el superbloque
    struct superbloque SB;
    if(bread(posSB, &SB) == -1){
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    struct inodo inodos[BLOCKSIZE/INODOSIZE]; //Para almacenar el array de inodos leido
    
    //BUscamos la posicion donde se encuentra el inodo correspondiente
    unsigned int posArrayInodos = SB.posPrimerBloqueAI; //Posicion inicial de AI
    posArrayInodos += (ninodo/(BLOCKSIZE/INODOSIZE)); //posicion de nuestro inodo

    if(bread(posArrayInodos, inodos) == -1){
        fprintf(stderr,"Error al leer el array de inodos\n");
        return -1;
    }

    //Guardamos y escribimos el inodo
    inodos[ninodo % (BLOCKSIZE/INODOSIZE)] = (*inodo); //Escribimos el inodo
    if(bwrite(posArrayInodos, inodos) == -1){ //Guardamos el array de inodos modificado
        fprintf(stderr, "Error al escribir el bloque de inodos\n");
        return -1;
    }

    return 0;
}


/**
 * Leemos un inodo y lo volcamos en la variable inodo pasada por referencia
 * Devolveremos 0 y el inodo en la variable de referencia si todo fue correcto,
 * en caso de error -1
*/
int leer_inodo(unsigned int ninodo, struct inodo *inodo){
    //Leemos el superbloque
    struct superbloque SB;
    if(bread(posSB, &SB) == -1){
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }
    
    struct inodo inodos[BLOCKSIZE/INODOSIZE];

    //BUscamos la posicion deonde se encuentra el bloque que queremos leer
    unsigned int posArrayInodos = SB.posPrimerBloqueAI; //Posicion primer inodo
    posArrayInodos += (ninodo/(BLOCKSIZE/INODOSIZE)); //posicion de nuestro inodo
    
    if(bread(posArrayInodos, inodos) == -1){ //Leemos el bloque
        fprintf(stderr,"Error al leer el array de indoso\n");
        return -1;
    }

    //Guardamos el bloque deseado dentro de la variable pasada por referencia
    *inodo = inodos[ninodo % (BLOCKSIZE/INODOSIZE)];
    return 0;

}

/**
 * Reserva el primer inodo libre y devuelve su número
 * Develvuelve le número del inodo reservado o -1 en caso de error
*/
int reservar_inodo(unsigned char tipo, unsigned char permisos){
    //Leemos el superbloque
    struct superbloque SB;
    if(bread(posSB, &SB) == -1){
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    if(SB.cantInodosLibres == 0){ //Comprobamos que hayan inodos libres
        fprintf(stderr,"No hay unodos libres\n");
        return -1;
    }

    //Actualizamos lista enalzada de inodos
    unsigned int posInodoReservado = SB.posPrimerInodoLibre; //Guardamos su puntero
    
    //EScirbimos los datos del inodo reservado
    struct inodo inodo;

    if(leer_inodo(posInodoReservado, &inodo) == -1){ //leemos el inodo que vamos a reservar
        fprintf(stderr, "Error al leer inodo\n");
        return -1;
    }
    SB.posPrimerInodoLibre = inodo.punterosDirectos[0]; //Actualizamos la lista enlazada
    inodo.tipo = tipo;
    inodo.permisos = permisos;
    inodo.nlinks = 1;
    inodo.tamEnBytesLog = 0;
    inodo.atime = time(NULL);
    inodo.ctime = time(NULL);
    inodo.mtime = time(NULL);
    inodo.numBloquesOcupados = 0;
    
    //inicializamos a 0 los punteros director
    for(int i = 0; i<12;i++){
        inodo.punterosDirectos[i] = 0;
    }

    //inicializamos los punteros indirectos a 0
    for(int j = 0;j<3;j++){
        inodo.punterosIndirectos[j] = 0;
    }

    //escribimos el inodo en la posicion reservada
    if(escribir_inodo(posInodoReservado, &inodo) == -1){
        fprintf(stderr, "Error al reservar el inodo\n");
        return -1;
    }

    //Actualizamos el superbloque
    SB.cantInodosLibres--;

    //EScribimos el superbloque para actualizarlo
    if(bwrite(posSB, &SB) == -1){
        fprintf(stderr, "Error al escribir el superbloque\n");
        return -1;
    }

    //DEvolvemos la posicion del inodo reservado
    return posInodoReservado;

};

/**
 * Función que devuelve el rango de puntero según el nblogico
*/
int obtener_nRangoBL(struct inodo *inodo, unsigned int nblogico, unsigned int *ptr)
{
    if (nblogico < DIRECTOS)
    { // <12 punteros directos
        *ptr = inodo->punterosDirectos[nblogico];
        return 0;
    }
    else if (nblogico < INDIRECTOS0)
    { // <268 punteros indirectos nivel 1
        *ptr = inodo->punterosIndirectos[0];
        return 1;
    }
    else if (nblogico < INDIRECTOS1)
    { // <65.804 punteros indirectos nivel 2
        *ptr = inodo->punterosIndirectos[1];
        return 2;
    }
    else if (nblogico < INDIRECTOS2)
    { // <16.843.020 punteros indirectos nivel 3
        *ptr = inodo->punterosIndirectos[2];
        return 3;
    }
    else
    { // SUperamos el rango!
        *ptr = 0;
        fprintf(stderr, "Bloque lógico fuera de rango\n");
        return -1;
    }
}

/**
 * Devuelve el índice dentro de un bloque de punteros dado el nivel_punteros y nblogico
*/
int obtener_indice(unsigned int nblogico, int nivel_punteros)
{
    if (nblogico < DIRECTOS) //ej. nblogico=8
    {
        return nblogico;
    }
    else if (nblogico < INDIRECTOS0)   //ej. nblogico=204
    {
        return nblogico - DIRECTOS;
    }
    else if (nblogico < INDIRECTOS1)  //ej. nblogico=30.004  
    {
        if (nivel_punteros == 2)
        {
            return ((nblogico - INDIRECTOS0) / NPUNTEROS);
        }
        else if (nivel_punteros == 1)
        {
            return ((nblogico - INDIRECTOS0) % NPUNTEROS);
        }
    }
    else if (nblogico < INDIRECTOS2) //ej. nblogico=400.004      
    {
        if (nivel_punteros == 3)
        {
            return ((nblogico - INDIRECTOS1) / (NPUNTEROS * NPUNTEROS));
        }
        else if (nivel_punteros == 2)
        {
            return (((nblogico - INDIRECTOS1) % (NPUNTEROS * NPUNTEROS)) / NPUNTEROS);
        }
        else if (nivel_punteros == 1)
        {
            return (((nblogico - INDIRECTOS1) % (NPUNTEROS * NPUNTEROS)) % NPUNTEROS);
        }
    }

    return -1;
}

/**
 * FUnción que obtiene el número de bloque físico correspondiente a un bloque lógico
 * de un determinado inodo.
 * 
 * Devuelve el número de bloque físico o -1 en caso de error
*/
int traducir_bloque_inodo(struct inodo *inodo, unsigned int nblogico, unsigned char reservar){
    unsigned int ptr, ptr_ant;
    int indice, nRangoBL, nivel_punteros;
    unsigned int buffer[NPUNTEROS];

    ptr = 0; ptr_ant = 0;
    nRangoBL = obtener_nRangoBL(inodo, nblogico, &ptr);
    nivel_punteros = nRangoBL;


    while(nivel_punteros > 0){
        if(ptr == 0){
            if(reservar == 0){
                return -1;
            }else{
                ptr = reservar_bloque();
                inodo->numBloquesOcupados++;
                inodo->ctime = time(NULL);
                if(nivel_punteros == nRangoBL){
                    inodo->punterosIndirectos[nRangoBL-1] = ptr;
                    #if DEBUGN4
                        printf("[traducir_bloque_inodo()→ inodo.punterosIndirectos[%i] = %i (reservado BF %i para punteros_nivel%i)]\n",
                           nRangoBL - 1, ptr, ptr, nivel_punteros);
                    #endif
                }else{
                    buffer[indice] = ptr;
                    #if DEBUGN4
                        printf("[traducir_bloque_inodo()→ inodo.punteros_nivel%i[%i] = %i (reservado BF %i para punteros_nivel%i)]\n",
                           nivel_punteros+1, indice, ptr, ptr, nivel_punteros);
                    #endif
                    bwrite(ptr_ant,buffer);
                }
                memset(buffer,0,BLOCKSIZE);
            }
        }else{
            bread(ptr,buffer);
        }

        indice = obtener_indice(nblogico,nivel_punteros);
        ptr_ant = ptr;
        ptr = buffer[indice];
        nivel_punteros--;
    }

    if(ptr == 0){
        if(reservar == 0){
            return -1;
        }else{
            ptr = reservar_bloque();
            inodo->numBloquesOcupados++;
            inodo->ctime = time(NULL);
            if(nRangoBL == 0){
                inodo->punterosDirectos[nblogico] = ptr;
                #if DEBUGN4
                  printf("[traducir_bloque_inodo()→ inodo.punterosDirectos[%i] = %i (reservado BF %i para BL %i)]\n",
                       nblogico, ptr, ptr, nblogico);
                #endif
            }else{
                buffer[indice] = ptr;
                #if DEBUGN4
                    printf("[traducir_bloque_inodo()→ inodo.punteros_nivel1[%i] = %i (reservado BF %i para BL %i)]\n",
                       indice, ptr, ptr, nblogico);
                #endif
                bwrite(ptr_ant,buffer);
            }
        }
    }

    return ptr;
}

/**
 * Función que libera el inodo pasado por parametro
 * Devuelve el número del inodo liberado o -1 en caso de error
*/
int liberar_inodo(unsigned int ninodo){
    struct inodo inodo;

    //Leemos el inodo que vamos a liberar
    if(leer_inodo(ninodo, &inodo) == -1){
        fprintf(stderr, "Error al leer el inodo!\n");
        return -1;
    }

    //Llamamos a la funcion que nos va a eliminar los bloques
    int bloquesLiberados = liberar_bloques_inodo(0, &inodo);
    if(bloquesLiberados == -1){
        fprintf(stderr, "Error al liebrar los bloques del inodo\n");
        return -1;
    }

    inodo.numBloquesOcupados -= bloquesLiberados; //Restamos los bloques liberados.

    //Actualizamos atributos del inodo
    inodo.tipo = 'l';
    inodo.tamEnBytesLog = 0;

    //Actualizamos la lista enlazada de inodos
    struct superbloque SB;

    if(bread(posSB, &SB) == -1){ //Leemos el superbloque
        fprintf(stderr, "Error al leer el superbloque\n");
        return -1;
    }

    //Actualizamos la lista
    inodo.punterosDirectos[0] = SB.posPrimerInodoLibre;
    SB.posPrimerInodoLibre = ninodo;
    SB.cantInodosLibres += 1;

    if(bwrite(posSB, &SB) == -1){ //Escribimos el superbloque
        fprintf(stderr, "Error al escribir el superbloque\n");
        return -1;
    }

    inodo.ctime = time(NULL);

    //Escribimos el inodo liberado para que se actualize
    if(escribir_inodo(ninodo, &inodo) == -1){
        fprintf(stderr, "Error al escribir el inodo\n");
        return -1;
    }

    return ninodo;


}

/**
 * Libera los bloques de un inodo apartir de un BL determinado
 * Devuelve la cantidad de bloques liberados o -1 en caso de error
*/
int liberar_bloques_inodo(unsigned int primerBL, struct inodo *inodo){

    unsigned int nivel_punteros,indice,ptr = 0;
    unsigned int nBL;
    unsigned int ultimoBL;
    int nRangoBL;
    unsigned int bloques_punteros[3][NPUNTEROS];
    unsigned char bufAux_punteros[BLOCKSIZE];
    int ptr_nivel[3];
    int indices[3];
    int liberados;

    liberados = 0;

    if(inodo->tamEnBytesLog == 0){
        return 0;
    }

    if(inodo->tamEnBytesLog % BLOCKSIZE == 0){
        ultimoBL = (inodo->tamEnBytesLog/BLOCKSIZE) - 1;
    }else{
        ultimoBL = (inodo->tamEnBytesLog/BLOCKSIZE);
    }

    #if DEBUGN6
        printf("[liberar_bloques_inodo()->primer BL: %i, ultimo BL: %i]\n", primerBL, ultimoBL);
    #endif
    memset(bufAux_punteros,0,BLOCKSIZE);
    for(nBL= primerBL; nBL <= ultimoBL; nBL++){ //recorrido BLs

        nRangoBL = obtener_nRangoBL(inodo, nBL, &ptr);
        if(nRangoBL < 0){ //ERROR FUERA DE RANOG
            fprintf(stderr, "Fuera de rango en obetener_nRangoBl\n");
            return -1;
        }

        nivel_punteros = nRangoBL;

        while(ptr > 0 && nivel_punteros > 0){
            indice = obtener_indice(nBL,nivel_punteros);
            if(indice == 0 || nBL == primerBL){
                bread(ptr, bloques_punteros[nivel_punteros-1]);
            }

            ptr_nivel[nivel_punteros-1] = ptr;
            indices[nivel_punteros -1] = indice;
            ptr = bloques_punteros[nivel_punteros-1][indice];
            nivel_punteros--;
        }

        if(ptr > 0){
            liberar_bloque(ptr);
            #if DEBUGN6
                printf(BLANCO_T"[liberar_bloques_inodo()-> liberado BF %i de datos para BL %i]\n", ptr, nBL);
            #endif
            liberados++;
            if(nRangoBL == 0){
                inodo->punterosDirectos[nBL] = 0;
            }else{
                nivel_punteros = 1;
                while(nivel_punteros <= nRangoBL){
                    indice = indices[nivel_punteros -1];
                    bloques_punteros[nivel_punteros-1][indice] = 0;
                    ptr = ptr_nivel[nivel_punteros-1];
                    if(memcmp(bloques_punteros[nivel_punteros-1], bufAux_punteros, BLOCKSIZE) == 0){
                        //No cuelgan más bloques ocupados, hay que liberar el bloque de punteros
                        liberar_bloque(ptr);
                        #if DEBUGN6
                            printf(BLANCO_T"[liberar_bloques_inodo()-> liberado BF %i de punteros_nivel%i correspondiente al BL %i\n", ptr, nivel_punteros,nBL);
                        #endif
                        liberados++;

                        //Incluir mejora saltando los bloques que no sea necesario explorar  
                        //al eliminar bloque de punteros
                        //... 
                        //Incluir mejora saltando los bloques que no sea necesario explorar  al valer 0 un puntero 
                        
                                           
                        if(nivel_punteros == nRangoBL){
                            inodo->punterosIndirectos[nRangoBL-1] = 0;
                        }
                        nivel_punteros++;
                    }else{
                        bwrite(ptr, bloques_punteros[nivel_punteros-1]);
                        // hemos de salir del bucle ya que no será necesario liberar los bloques de niveles
                        // superiores de los que cuelga

                        nivel_punteros = nRangoBL+1;
                    }   
                }
            }
        }else{
            //Incluir mejora de saltos...
           
        }
    }
    #if DEBUGN6
        printf("[liberar_bloques_inodo()-> total bloques liberados: %i]\n", liberados);
    #endif
    return liberados;
}


/*

int previo;
                        switch (nRangoBL){
                        case 1:
                            previo = nBL;
                            nBL = INDIRECTOS0 -1;
                            printf(VERDE_T"1) Pasamos de BL%i a BL%i\n", previo, nBL);
                            break;
                        case 2:
                            
                            if(nivel_punteros == 1 && nivel_punteros == nRangoBL){
                                previo = nBL;
                                nBL += (NPUNTEROS - indice) - 1;
                                  printf(VERDE_T"2.1) Pasamos de BL%i a BL%i\n", previo, nBL);
                            } else if (nivel_punteros == nRangoBL){
                                previo = nBL;
                                nBL = INDIRECTOS1 -1;
                                  printf(VERDE_T"2.2) Pasamos de BL%i a BL%i\n", previo, nBL);
                            }
                          
                            break;
                        case 3:
                            previo = nBL;
                            if(nivel_punteros == 1){
                                nBL += (NPUNTEROS - indice) - 1;
                            }else if(nivel_punteros == 2){
                                nBL += (NPUNTEROS - indice)*NPUNTEROS - 1;
                            }
                            printf(VERDE_T"Pasamos de BL%i a BL%i\n", previo, nBL);
                            break;
                        }


*/