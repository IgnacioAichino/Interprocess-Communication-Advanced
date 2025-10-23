#include <unistd.h>  
#include <netdb.h> 
#include <netinet/in.h> 
#include <sys/socket.h> 
#include <sys/un.h>
#include <sys/types.h> 
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h> 
#include <string.h>
#include <time.h>
#include <zlib.h>
#include "../include/cJSON.h"




#define PORT 8080
#define BUF_SIZE  1000000  
#define BACKLOG 4097     //max queue connection
#define SOCKET_FILE "socketFile"

typedef struct Data{
    //Data for /proc/meminfo
    int free;
    //Data for /proc/loadavg
    char *loadAVG;   
} Data;


int sockfd;  //socket file descripitor  

char *getChecksum(long int bytes_sent, char *output);
int getMemory();
char* getLoad();
char* infoJSON();



void serverLOCAL(){
    unlink(SOCKET_FILE);

    unsigned int len;     //len address client
    int client_N=0;   //contador para identificar client
    struct sockaddr_un servaddr, client;

    long int len_buffer;                   
    char read_buffer[BUF_SIZE];   


    //create socket LOCAL
    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Falla en la creacion del socket\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Server LOCAL: Socket creado!\n");
    }

    //clear struct
    memset(&servaddr, 0, sizeof(servaddr));

    //define IP and path socket LOCAL
    servaddr.sun_family= AF_UNIX;
    stpcpy(servaddr.sun_path, SOCKET_FILE);

    // Binding 
    if ((bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) {
        perror("socket bind failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Bind correcto..\n");
    }

    //Listen
    if ((listen(sockfd, BACKLOG)) != 0) {
        perror("Listen failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Server listening... in AF_UNIX\n\n");
    }


    //strcuture len for client
    len = sizeof(client);

    //DATA CLIENT READ
    while(1){
        int connfd = accept(sockfd, (struct sockaddr *)&client, &len);
        client_N++;

        int pid = fork();
        if(pid == 0){                  
            if (connfd < 0) { 
                perror("Conexion NO aceptada");
                client_N--;
                exit(EXIT_FAILURE);       
            } 
            else{  
                while(1){     
                    len_buffer = recv(connfd, read_buffer, BUF_SIZE,0);

                    if(len_buffer == -1){
                        perror("Falla al leer informacion");
                    }
                    else if(len_buffer == 0){
                        printf("\nSERVER LOCAL: El [CLIENT %d LOCAL] finalizo el socket de conexion\n\n", client_N);
                        close(connfd);
                        exit(EXIT_SUCCESS);
                    }
                    else{
                        printf("[CLIENT %d LOCAL]: %s \n", client_N, read_buffer);
                        Data data; //strcut for mem info and load sys
                        char *msj_json= infoJSON(data);
                        long int bytes_sent= send(connfd,msj_json,strlen(msj_json),0);

                        char *checksum_str= getChecksum(bytes_sent, msj_json);
                        printf("Checksum CRC32: %s\n", checksum_str);

                        //Espero confirmacion del cliente
                        recv(connfd, read_buffer, BUF_SIZE,0);
                        //SEND CHECKSUM
                        send(connfd, checksum_str, strlen(checksum_str), 0);

                    }                              

                }            
            }  
        } 
    }
}    

char *getChecksum(long int bytes_sent, char *output){
                           
    unsigned long crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, (const Bytef *)output,(unsigned int)bytes_sent);
    
    char result[400];
    snprintf(result, sizeof(result), "%lx", crc);

    return strdup(result);
}


int getMemory(){

    FILE* fp;
    size_t bytes_read;
    char buffer[500];
    char* match;
    int free;

    fp= fopen("/proc/meminfo", "r");    
    if(fp == NULL){
        printf("No se pudo abrir el file /proc/meminfo");
        exit(0);
    }

    //Read file
    bytes_read= fread(buffer, 1, sizeof(buffer), fp);
    fclose(fp);
    if(bytes_read == 0){
        printf("No se pudo leer el file /proc/meminfo");
        exit(0);
    }

    //NULL terminate text
    buffer[bytes_read]= '\0';

    //Find free
    match= strstr(buffer, "MemFree");
    if(match == NULL){
        printf("No matcheo substring en /proc/meminfo");
        exit(0);
    }

    sscanf(match, "MemFree: %d", &free);
    return free;
    
}

char* getLoad(){
    FILE* fp;
    size_t bytes_read;
    char buffer[500];

    fp= fopen("/proc/loadavg", "r");    
    if(fp == NULL){
        printf("No se pudo abrir el file /proc/loadavg");
        exit(0);
    }

    //Read file
    bytes_read= fread(buffer, 1, sizeof(buffer), fp);
    fclose(fp);
    if(bytes_read == 0){
        printf("No se pudo leer el file /proc/loadavg");
        exit(0);
    }

    //NULL terminate text
    buffer[bytes_read]= '\0';
    
    return strdup(buffer);
    
}

char *infoJSON(Data data){

    cJSON *object_json= cJSON_CreateObject();

    data.free= getMemory();
    data.loadAVG= getLoad();

    cJSON *mem_info=  NULL;
    mem_info= cJSON_AddArrayToObject(object_json, "MEM info");

    cJSON *info= cJSON_CreateObject();
    cJSON_AddNumberToObject(info, "Memory free MB: ", (data.free)/1000);
    cJSON_AddStringToObject(info, "Load: ", data.loadAVG);
    
    time_t t;   
    time(&t);   
    cJSON_AddStringToObject(info, "Date:", ctime(&t));
    cJSON_AddItemToArray(mem_info, info);

    return cJSON_Print(object_json);

}

void closeSocketLOCAL(){
    printf("Cerrado socket LOCAL...\n");
    close(sockfd);
}