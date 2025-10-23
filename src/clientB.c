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
#define MSG_DELIMITER "\n"
#define PORT 8080
#define BUF_SIZE  1000000  
#define CHUNK_SIZE 1024

char *formatJSON(char buffer[BUF_SIZE]);
char* recibirZIP( int sockfd);
void cheksumVerify(char* checksum, int sockfd);

int main(){

    char buffer[BUF_SIZE];
    size_t buffer_len;
    int flag_end;
    char end_str[5];


    int sockfd ;
    struct sockaddr_in6 servaddr;

    //socket create
    sockfd = socket(AF_INET6, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Falla en la creacion del socket\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("CLIENT IPv6: Socket creado!\n");
    }

    //clear struct
    memset(&servaddr, 0, sizeof(servaddr));

    //set ip and port
    servaddr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, "::1", &servaddr.sin6_addr);
    servaddr.sin6_port = htons(PORT);        

    if (connect(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) != 0) {
        printf("Connection with the server failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf(WHITE);
        printf("CLIENT IPv6:  interpreta el siguiente comando\n\n");
        printf(GREEN);   
        printf("      journalctl -n X\n\n");
        printf(WHITE);
        printf( "Sindo X un entero definido por el usario\n"
                "Recibe un .zip con la salida solicitada\n"
                "Su PID es: %d\n"
                "\nPara finalizar conexion ingrese EXIT\n\n", getpid());
        strcpy(end_str, "EXIT");
    }

    while(1){
        printf(CYAN);   
        printf("CLI-Client-B$ ");
        printf(WHITE);
        fgets(buffer, sizeof(buffer), stdin);

        buffer_len= strlen(buffer);
        buffer[buffer_len - 1]= '\0';

        flag_end= strcmp(buffer, end_str);
        if(flag_end != 0){
                                  
            //CHECK COMMANDO                            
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
                char *checksum = recibirZIP(sockfd);
                cheksumVerify(checksum, sockfd);              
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


void cheksumVerify(char* checksum, int sockfd){
    
    send(sockfd, "Verificacion", CHUNK_SIZE,0);
    char file_name[30];
    sprintf(file_name, "clientePID%d.zip", getpid());

    char checksum_server[BUF_SIZE];
    recv(sockfd, checksum_server, BUF_SIZE,0);
    
    if(strcmp(checksum_server, checksum) == 0){
        printf("Checksum CRC32 calculado: %s\n", checksum);
        printf("ZIP recibido successfull. ----> FILE NAME: %s\n", file_name);
    }
    else{
        //BORRO LO RECIBIDO POR SER INCORRECTO  
        remove(file_name);
        printf("FAIL CHECKSUM");
    }

    return;
}



char* recibirZIP( int sockfd){
     
    char buffer[BUF_SIZE];
    char file_name[30];
    FILE *fp;
    long int bytes_received;
    unsigned int total_bytes_received = 0;
    unsigned long crc = crc32(0L, Z_NULL, 0);
    char cheksum[BUF_SIZE]="";

    sprintf(file_name, "clientePID%d.zip", getpid());

    // Open file for writing
    fp = fopen(file_name, "wb");
    if (fp == NULL) {
        perror("Failed to open file for writing");
        exit(EXIT_FAILURE);
    }


    // Receive file chunk from server
    int flag_complete = 1;
    while(flag_complete){

        bytes_received = recv(sockfd, buffer, CHUNK_SIZE, 0);
        
        if(bytes_received == CHUNK_SIZE){
            fwrite(buffer, sizeof(char), (size_t)bytes_received, fp);
            total_bytes_received += (unsigned int)bytes_received;
            printf("Bytes chunk %ld, total bytes recibido: %d\n", bytes_received, total_bytes_received);
        }
        //Ultimo chunk
        if(bytes_received < CHUNK_SIZE){
            fwrite(buffer, sizeof(char), (size_t)bytes_received, fp);
            total_bytes_received += (unsigned int)bytes_received;
            printf("Bytes chunk %ld, total bytes recibido: %d\n", bytes_received, total_bytes_received);
            flag_complete= 0;
        }

        crc += crc32(crc, (const Bytef *)cheksum,(unsigned int)bytes_received);      
    }
    fclose(fp);

    char checksum_str[400];
    snprintf(checksum_str, sizeof(checksum_str), "%lx", crc);
    return strdup(checksum_str);

}
