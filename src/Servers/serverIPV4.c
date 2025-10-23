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
#include <syslog.h>
#include "../include/cJSON.h"
#include <zlib.h>
#include <time.h>

#define PORT 8080
#define BUF_SIZE  1000000  
#define BACKLOG 4097     //max queue connection
#define CODE_FAILURE 404
#define CODE_SUCCESS 200
#define MSG_DELIMITER "END_COMMAND"
#define CHUNK_SIZE 1024

int sockfdIPV4;  //socket file descripitor  


char *codeServerJSON(int CODE);
char *getJOURNAL(char *read_buffer, int client_N );
void sendJournal(int connfd, char* output);

void serverIPV4(){
    
    unsigned int len;     //len address client
    int client_N=0; //contador para identificar client
    struct sockaddr_in servaddr, client; 

    //data information
    long int len_buffer;                   
    char read_buffer[BUF_SIZE];   


    //socket create
    sockfdIPV4 = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfdIPV4 == -1) {
        perror("Falla en la creacion del socket\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Server IPv4: Socket creado!\n");
    }

    //clear strcuture srv
    memset(&servaddr, 0, sizeof(servaddr));

    //definicion ip y puerto
    servaddr.sin_family= AF_INET;
    servaddr.sin_addr.s_addr= htonl(INADDR_ANY);
    servaddr.sin_port= htons(PORT);

    // Binding 
    if ((bind(sockfdIPV4, (struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) {
        perror("socket bind failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Bind correcto.\n");
    }

    //Listen
    if ((listen(sockfdIPV4, BACKLOG)) != 0) {
        perror("Listen failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Server listening.. in AF_INET\n\n");
    }

    //strcuture len for client
    len = sizeof(client);

    //Accept DATA client
    while(1){
        int connfd = accept(sockfdIPV4, (struct sockaddr *)&client, &len);
        client_N++; //nro de cliente aceptado

        int pid = fork();
        if(pid == 0){                
            if (connfd < 0) { 
                perror("Conexion NO aceptada");
                client_N--;
                exit(EXIT_FAILURE);       
            } 
            else{  
                while(1){     
                    //READ MSJ
                    len_buffer = recv(connfd, read_buffer, BUF_SIZE,0);

                    if(len_buffer == -1){
                        perror("Falla al leer informacion");
                    }
                    else if(len_buffer == 0){
                        printf("\nSERVER IPv4: El [CLIENT %d IPv4] finalizo el socket de conexion\n\n", client_N);
                        close(connfd);
                        exit(EXIT_SUCCESS);
                    }
                    else{    
                        //CHECK COMMANDO
                        char *search_str = "journalctl";
                        if (strstr(read_buffer, search_str) == NULL){

                            openlog("server.log", LOG_PID, LOG_INFO);
                            syslog(LOG_INFO, "[CLIENTE %d]: BAD COMMAND: %s",client_N, read_buffer);
                            closelog();
                            
                            printf("[CLIENT %d IPv4]: %s\n",client_N, read_buffer); 
                            //RESPUESTA DEL SERVIDOR --> CODE 404 --> comando invalido 
                            char *msj_json= codeServerJSON(CODE_FAILURE);
                            send(connfd,msj_json,strlen(msj_json),0);
                        }
                        else{
                            //COMANDO VALIDO
                            openlog("server.log", LOG_PID, LOG_INFO);
                            syslog(LOG_INFO, "[CLIENTE %d]: INPUT JOURNALCTL: %d CODE_SUCCESS",client_N, CODE_SUCCESS);
                            closelog();

                            char *output= getJOURNAL(read_buffer, client_N); 
                            sendJournal(connfd, output);
                          
                            //Espero confirmacion del cliente
                            recv(connfd, read_buffer, BUF_SIZE,0);
                        }
                           
                    }            
                }  
            } 
        }
    }    
}

void sendJournal(int connfd, char* output){
    size_t bytes_sent = 0;
    size_t buffer_len = strlen(output);
    size_t total_sent = 0;
    
    while (total_sent < buffer_len) {
        bytes_sent = (size_t)send(connfd, output + total_sent, CHUNK_SIZE, 0);
        total_sent += bytes_sent;
    }

    send(connfd, "END_COMMAND", strlen("END_COMMAND"), 0);
}



char *getJOURNAL(char *read_buffer, int client_N ){

    strcat(read_buffer, " -o json-pretty");
    printf("[CLIENT %d IPv4]: %s\n",client_N, read_buffer);
    
    FILE *FileOpen;    
    char buffer_aux[BUF_SIZE];                        
    FileOpen = popen(read_buffer, "r");  

    char output[BUF_SIZE]= "";
    while (fgets(buffer_aux, BUF_SIZE, FileOpen) != NULL) {
        strcat(output, buffer_aux);
    }

    pclose(FileOpen); 
    return strdup(output);
}



char *codeServerJSON(int CODE){
    
    cJSON *object_json= cJSON_CreateObject();

    cJSON *dataJSON=  NULL;
    dataJSON= cJSON_AddArrayToObject(object_json, "SERVER SOCKET IPV4");

    cJSON *info= cJSON_CreateObject();
    cJSON_AddNumberToObject(info, "PID Server: ", getpid());
    cJSON_AddNumberToObject(info, "CODE: ", CODE);
    cJSON_AddStringToObject(info, "MOTIVO:", "comando invalido");
    
    time_t t;   
    time(&t);   
    cJSON_AddStringToObject(info, "Date:", ctime(&t));
    
    cJSON_AddItemToArray(dataJSON, info);

    return cJSON_Print(object_json);
}


void closeSocketIPV4(){
    printf("Cerrado socket IPV4...\n");
    close(sockfdIPV4);
}