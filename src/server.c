
#include "include/socketIPV4.h"
#include "include/socketIPV6.h"
#include "include/socketLOCAL.h"
#include <stdio.h>
#include <unistd.h>  
#include <signal.h>
#include <stdlib.h> 


#define PORT 8080
#define BUF_SIZE  1000000  
#define BACKLOG 5     //max queue connection
#define SOCKET_FILE "socketFile"


void sigintHandler();


int main(){


    printf("SERVIDOR SOCKETS\n");
    printf("Este servidor recibe mensajes de clientes mediante el uso de SOCKETS: \n\n");

    int pidIPV4= fork();
    if( pidIPV4 == 0){       
        serverIPV4();
    }

    int pidIPV6= fork();
    if(pidIPV6 == 0){
        serverIPV6();
    }

    int pidLOCAL= fork();
    if(pidLOCAL == 0){
        
        serverLOCAL();

        return 0;
    }

    while(1){
        signal(SIGINT, sigintHandler );    

    }

}

void sigintHandler(){

    printf("\n---------------\n");
    closeSocketIPV4();
    closeSocketLOCAL();
    closeSocketIPV6();

    exit(EXIT_SUCCESS);

}