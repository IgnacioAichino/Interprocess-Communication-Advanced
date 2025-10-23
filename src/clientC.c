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
#include <zlib.h>
#include "include/cJSON.h"
#include <time.h>

#define CYAN "\033[036m"
#define WHITE  "\033[037m"
#define MSG_DELIMITER "\n"
#define PORT 8080
#define BUF_SIZE  1000000 
#define SOCKET_FILE "socketFile"

char *formatJSON(char buffer[BUF_SIZE]);
void validarChecksum(char *buffer, char *checksum_server, long int bytes_received);

int main(){

    char buffer[BUF_SIZE];
    size_t buffer_len;
    int flag_end;
    char end_str[5];


    int sockfd  ;
    struct sockaddr_un servaddr;

    //create socket
    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Falla en la creacion del socket\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("CLIENT LOCAL: Socket creado!\n");
    }

    memset(&servaddr, 0, sizeof(servaddr));

    //set ip and path file socket
    servaddr.sun_family = AF_UNIX;
    stpcpy(servaddr.sun_path, SOCKET_FILE);
      

    if (connect(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) != 0) {
        printf("connection with the server failed...\n");
        exit(0);
    }
    else{
        printf("connected to the server..\n");
        printf("\nCLIENT LOCAL: Este cliente puede enviar string y recibe informacion del sistema del servidor \n"
                "Memoria libre y Load AVG\n"
                "Para finalizar conexion ingrese EXIT\n\n");
        strcpy(end_str, "EXIT");
    }

    while(1){

        printf(CYAN);   
        printf("CLI-Client-C$ ");
        printf(WHITE);
        fgets(buffer, sizeof(buffer), stdin);

        buffer_len= strlen(buffer);
        buffer[buffer_len - 1]= '\0';

        flag_end= strcmp(buffer, end_str);
        if(flag_end != 0){
            char *msj_json= formatJSON(buffer);
            send(sockfd,msj_json,strlen(msj_json),0);

            //RESPUESTA DEL SERVIDOR
            long int bytes_received= recv(sockfd, buffer, BUF_SIZE,0);

            send(sockfd, MSG_DELIMITER, 1, 0);
         
            //RECIBO CHECKSUM                
            char checksum_server[BUF_SIZE];                
            recv(sockfd, checksum_server, BUF_SIZE,0);
            validarChecksum(buffer, checksum_server, bytes_received);
            
        }
        else{
            printf("CONEXION FINALIZADA\n");
            close(sockfd); 
            exit(0);
        }       

    }
   

    return 0;
}


void validarChecksum(char *buffer, char *checksum_server, long int bytes_received ){
    
    unsigned long crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, (const Bytef *)buffer, (unsigned int)bytes_received);

    //VALIDAR Journal checksum
    char checksum_str[400];
    snprintf(checksum_str, sizeof(checksum_str), "%lx", crc);

    if(strcmp(checksum_str, checksum_server) == 0){
        printf("%s \n", buffer);
        printf("Checksum succesfull\n");
    }
    else{
        printf("Checksum Fail\n");
    }

}

char *formatJSON(char buffer[BUF_SIZE]){
    
    cJSON *object_json= cJSON_CreateObject();

    cJSON *dataJSON=  NULL;
    dataJSON= cJSON_AddArrayToObject(object_json, "CLIENTE info");

    cJSON *info= cJSON_CreateObject();
    cJSON_AddNumberToObject(info, "PID client: ", getpid());
    cJSON_AddStringToObject(info, "MENSAJE: ", buffer);
    
    time_t t;   
    time(&t);   
    cJSON_AddStringToObject(info, "Date message:", ctime(&t));
    
    cJSON_AddItemToArray(dataJSON, info);


    return cJSON_Print(object_json) ;
}