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
#include "../include/cJSON.h"
#include <time.h>
#include <zlib.h>
#include <sys/stat.h>




#define PORT 8080
#define BUF_SIZE  1000000  
#define CHUNK_SIZE 1024
#define BACKLOG 4097     //max queue connection
#define CODE_FAILURE 404
#define CODE_SUCCESS 200


int sockfdIPV6;  //socket file descripitor  

void createZIP(char* read_buffer, int client_N);
char *replyJSON(int CODE, int client_N);
char*  sendZIP(int client_N, int connfd);    
void sendChecksum(char* checksum, int connfd);

void serverIPV6(){
    unsigned int len;     //len address client
    int client_N=0;     //contador para identificar client
    struct sockaddr_in6 servaddr, client; 
    long int len_buffer;                   
    char read_buffer[BUF_SIZE];   


    //socket create ipv6
    sockfdIPV6 = socket(AF_INET6, SOCK_STREAM, 0);
    if (sockfdIPV6 == -1) {
        perror("Falla en la creacion del socket\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Server IPv6: Socket creado!\n");
    }

    //clear struct
    memset(&servaddr, 0, sizeof(servaddr));

    //set ipv6
    servaddr.sin6_family= AF_INET6;
    inet_pton(AF_INET6, "::1", &servaddr.sin6_addr);
    servaddr.sin6_port= htons(PORT);

    // Binding 
    if ((bind(sockfdIPV6, (struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) {
        perror("Socket bind failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Bind correcto.. \n");
    }

    //Listen
    if ((listen(sockfdIPV6, BACKLOG)) != 0) {
        perror("Listen failed...\n");
        exit(EXIT_FAILURE);
    }
    else{
        printf("Server listening.. in AF_INET6\n\n");
    }

    //strcuture len client 
    len = sizeof(client);

    //Accept DATA client
    while(1){
        int connfd = accept(sockfdIPV6, (struct sockaddr *)&client, &len);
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
                        printf("\nSERVER IPv6: El [CLIENT %d IPv6] finalizo el socket de conexion\n\n",client_N);
                        close(connfd);
                        exit(EXIT_SUCCESS);
                    }
                    else{    
                        //CHECK COMMANDO                            
                        char *search_str = "journalctl";

                        if (strstr(read_buffer, search_str) == NULL){ 
                            
                            printf("[CLIENT %d IPv6]: %s\n",client_N, read_buffer);
                            //RESPUESTA DEL SERVIDOR --> CODE 404 --> comando invalido 
                            char *msj_json= replyJSON(CODE_FAILURE, client_N);
                            send(connfd,msj_json,strlen(msj_json),0);
                        }
                        else{
                            createZIP(read_buffer, client_N);
                            char *checksum = sendZIP(client_N, connfd); 
                            printf("Checksum CRC32: %s\n", checksum);
                            recv(connfd, read_buffer, BUF_SIZE,0);
                            sendChecksum(checksum, connfd);                       
                        }                                        
                    }            
                }  
            } 
        }
    }    
}

void sendChecksum(char* checksum, int connfd){
    send(connfd, checksum, strlen(checksum), 0);
    return;
}


char* sendZIP(int client_N, int connfd){
    
    char buffer[BUF_SIZE];
    char zip_send[13];
    sprintf(zip_send, "cliente%d.zip", client_N);

    //CRC para checksum
    unsigned long crc = crc32(0L, Z_NULL, 0);
    char cheksum[BUF_SIZE]="";

    FILE *fp;
    struct stat file_stat;
    off_t offset = 0;
    int file_size;  
    long unsigned int bytes_read;
	long int bytes_sent;
    
    //Open zip
    fp = fopen(zip_send, "rb");
    if (fp == NULL) {
        perror("fopen FAIL en zip read");
        exit(EXIT_FAILURE);
    }

    //Get file size
    if (fstat(fileno(fp), &file_stat) < 0) {
        perror("Failed to get file size");
        exit(EXIT_FAILURE);
    }
    file_size = (int)file_stat.st_size;

    printf("FILE SIZE: %d\n", file_size);



    //Send file to client in chunks
    while (offset < file_size) {
        //Read chunk 
        bytes_read = fread(buffer, sizeof(char), CHUNK_SIZE, fp);
        
        if (bytes_read == 0) {
            perror("Failed to read from file");
            exit(EXIT_FAILURE);
        }

        //Send chunk 
        bytes_sent = send(connfd, buffer, bytes_read, 0);
        if (bytes_sent < 0) {
            perror("Failed to send data");
            exit(EXIT_FAILURE);
        }

        offset += bytes_sent; 
        crc += crc32(crc, (const Bytef *)cheksum,(unsigned int)bytes_sent);  
        printf("Bytes sent: %ld, total bytes sent: %ld\n", bytes_sent, offset);
    }
  
    fclose(fp);
    remove(zip_send);


    char checksum_str[400];
    snprintf(checksum_str, sizeof(checksum_str), "%lx", crc);
    return strdup(checksum_str); 
}

 
void createZIP(char* read_buffer, int client_N){

    char file_client[13];
    sprintf(file_client, "cliente%d.txt", client_N);
    
    //FILE para guardar output
    //---------------------------
    FILE* fp;
    if ((fp = fopen(file_client, "a")) == NULL) {
        perror("fopen FAIL");
        exit(EXIT_FAILURE);
    }

    strcat(read_buffer, " -o json-pretty");
    printf("[CLIENT %d IPv6]: %s\n",client_N, read_buffer);

    FILE *FileOpen;                          
    FileOpen = popen(read_buffer, "r"); 

    // scribir salida JSON recibida en el archivo
    while (fgets(read_buffer, BUF_SIZE, FileOpen) != NULL) {
        fprintf(fp, "%s", read_buffer);
    }
    
    fclose(fp);
    pclose(FileOpen); 
    //------------------------------------

    //ZIP CREATE
    char zip_file[13];
    sprintf(zip_file, "cliente%d.zip", client_N);
    
    gzFile zip= gzopen(zip_file, "wb");
    if(zip == NULL){
        printf("ERROR ZIP");
        exit(EXIT_FAILURE);
    }
    

    //Leer el archivo y escribirlo en el archivo comprimido
    if ((fp = fopen(file_client, "r")) == NULL) {
        exit(EXIT_FAILURE);
    }

    long unsigned int len;
    while ((len = fread(read_buffer, 1, sizeof(read_buffer), fp)) > 0) {      
        if (gzwrite(zip, read_buffer, (unsigned int)len) == 0) {
            perror("gzwrite");
            exit(EXIT_FAILURE);
        }
    }

    gzclose(zip);
    fclose(fp);
    
    remove(file_client);
}

char *replyJSON(int CODE, int client_N){
    
    cJSON *object_json= cJSON_CreateObject();
    cJSON *dataJSON=  NULL;
    dataJSON= cJSON_AddArrayToObject(object_json, "SERVER SOCKET IPV6");

    cJSON *info= cJSON_CreateObject();

    if(CODE == CODE_FAILURE){

        cJSON_AddNumberToObject(info, "PID Server: ", getpid());
        cJSON_AddNumberToObject(info, "CODE: ", CODE);
        cJSON_AddStringToObject(info, "MOTIVO:", "comando invalido");
        
        time_t t;   
        time(&t);   
        cJSON_AddStringToObject(info, "Date:", ctime(&t));
        
        cJSON_AddItemToArray(dataJSON, info);

        return cJSON_Print(object_json);
    }
    else{

        cJSON_AddNumberToObject(info, "PID Server: ", getpid());
        cJSON_AddNumberToObject(info, "CODE: ", 200);

        char zip_file[50];
        sprintf(zip_file, "ClientesIPv6/client%d.zip", client_N);
        cJSON_AddStringToObject(info, "PATH ZIP:  ", zip_file);
        
        time_t t;   
        time(&t);   
        cJSON_AddStringToObject(info, "Date:", ctime(&t));
        
        cJSON_AddItemToArray(dataJSON, info);

        return cJSON_Print(object_json) ;

    }

}


void closeSocketIPV6(){
    printf("Cerrado socket IPV6...\n");
    close(sockfdIPV6);
}


