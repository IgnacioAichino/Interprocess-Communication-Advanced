#include <unistd.h>  
#include <netdb.h> 
#include <netinet/in.h> 
#include <sys/socket.h> 
#include <sys/types.h> 
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h> 
#include <string.h>
#include <time.h>
#include "include/cJSON.h"
#include <zlib.h>

#define CYAN "\033[036m"
#define WHITE  "\033[037m"
#define GREEN "\033[032m"
#define CHUNK_SIZE 1024
#define MSG_DELIMITER "END_COMMAND"
#define PORT 8080
#define BUF_SIZE  1000000  


void recibirJournal(int sockfd);

int main(){

    char buffer[BUF_SIZE];
    size_t buffer_len;
    int flag_end;
    char end_str[5];


    int sockfd;
    struct sockaddr_in servaddr;

    //socket create
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Falla en la creacion del socket\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("CLIENT IPv4: Socket creado!\n");
    }

    //clear strcut
    memset(&servaddr, 0, sizeof(servaddr));

    //set ip and port
    servaddr.sin_family= AF_INET;
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    //servaddr.sin_addr.s_addr= htonl(INADDR_ANY);
    servaddr.sin_port= htons(PORT);        

    if (connect(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) != 0) {
        printf("Connection with the server failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Connected to the server... ACK\n\n");

        printf(WHITE);
        printf("CLIENT IPv4:  interpreta el siguiente comando\n\n");
        printf(GREEN);   
        printf("      journalctl -n X\n\n");
        printf(WHITE);
        printf( "Sindo X un entero definido por el usario\n"
                "\nPara finalizar conexion ingrese EXIT\n\n");
        strcpy(end_str, "EXIT");
    }

    while(1){
        printf(CYAN);   
        printf("CLI-Client-A$ ");
        printf(WHITE);
        fgets(buffer, sizeof(buffer), stdin);

        buffer_len= strlen(buffer);
        buffer[buffer_len - 1]= '\0';

        flag_end= strcmp(buffer, end_str);
        if(flag_end != 0){

            char *search_str = "journalctl";
            if (strstr(buffer, search_str) == NULL){ 
                send(sockfd,buffer,buffer_len,0);
                //RESPUESTA DEL SERVIDOR
                bzero(buffer, sizeof(buffer));                                  
                recv(sockfd, buffer, BUF_SIZE,0);
                printf("%s\n", buffer);
            }
            else{
                 //SEND COMMAND
                send(sockfd,buffer,buffer_len,0);
                bzero(buffer, sizeof(buffer));  
                
                //RESPUESTA DEL SERVIDOR
                recibirJournal(sockfd);   
                send(sockfd, MSG_DELIMITER, 1, 0);
            }
        }
        else{
            printf("CONEXION FINALIZADA\n");
            close(sockfd); 
            exit(0);
        }       

    }
   
    return 0;
}

void recibirJournal(int sockfd){
    char *buffer = malloc(sizeof(char) * CHUNK_SIZE);
    memset(buffer, 0, CHUNK_SIZE); // inicializar el buffer a cero
    
    ssize_t bytes_recv = 0;
    ssize_t tota_bytes_recv = 0;

    while (1) {
        bytes_recv = recv(sockfd, buffer, CHUNK_SIZE, 0);

        if (bytes_recv == -1) {
            perror("Error al recibir datos del servidor");
            exit(EXIT_FAILURE);
        }
        if (bytes_recv == 0) {
            break; 
        }

        tota_bytes_recv += bytes_recv;

        char* end_marker = strstr(buffer, MSG_DELIMITER);
        if(end_marker != NULL){
            break;
        }
       
        //Mostrar salida journal
        printf("%s", buffer);
        memset(buffer, 0, CHUNK_SIZE);
        

    }
}

