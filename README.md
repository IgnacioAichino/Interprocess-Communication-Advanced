# Laboratorio 2 - Interprocess Communication Advanced
### SOII - FCEFyN - UNC - 2023


## Introduccion:

La finalidad de este trabajo es poder hacer uso de socket como mecanismo de IPC y poder establecer una arquitectura cliente-servidor con tres tipos de clientes distintos. Es decir que se usaran tres tipos de familia socket en el servidor para servir la comunicacion. 

Socket es un mecanismo de IPC (InterProcess Communication). Tiene ventajas sobre los mecanismos IPC conocidos como FIFO, messages queue, etc. El uso de sockets nos permite comunicar procesos que están en la misma máquina o red.

Se utilizará el modelo cliente-servidor, de manera que podamos comunicar los clientes a la dirección conocida del servidor y este responda los pedidos realizados por los clientes. 
Mediante esta abstracción que generan los sockets para la comunicación, utilizamos 3 tipos de socket distintos en el servidor para sostener la comunicación.

## Compilacion

##  ZLIB

Este proyecto hace uso de la libreria _zlib_ y para hacer uso de ella es necesario instalarla en nuestro sistema. A continuacion se presenta una guia: 

```bash
wget https://zlib.net/zlib-1.2.13.tar.gz
tar -xf zlib-1.2.13.tar.gz
cd zlib-1.2.13
./configure
make
sudo make install
```

## CMAKE

Este proyecto cuenta con la posibilidad de utilizar la herramienta CMake para la compilacion.  En la raiz de este proyecto encontrara el file **_CMakeList.txt_** para llevar adelante la compilacion:

To run `CMake` we need to execute

```bash
mkdir build && cd build
cmake ..
make
```

 
Este comando genera 3 ejecutables,  llamados  **_server_**, **_client1_** , **_client2_** , **_client3_**

## Desarrollo

Para comprender el flujo de datos en la arquitectura cliente-servidor con sockets se elige el siguiente esquema

![arq](img/arq.png)

Tanto en el cliente como en el servidor llamaremos a la función _int socket()_ para crear el socket.

Como se ve en la arquitectura el servidor necesita realizar un _bind()_ y _listen()_ .
Con bind() se puede asociar la estructura correspondiente a file descriptor asociado al socket creado. Esta estructura que se menciona se denomina sockaddr. Esta estructura se usa para almacenar la dirección del socket y depende del tipo de socket utilizado y protocolo, ya que la estructura puede cambiar.

El cliente puede optar por no realizar una asociación de dirección a su socket. Para el caso de un servidor es esencial porque publicando esa dirección va a poder ser contactado.

Luego de poder asociar esta estructura en el servidor, se necesita llamar la función _listen()_. 
En este caso el servidor debe conectarse al socket y esperar por una conexión con la función _accept()_

En el cliente siguiendo la arquitectura, para vincularse con el servidor hace uso de la función _connect()_



## Server

Para este servidor se decidió trabajar con la siguientes familia de socket y su protocolos:

- TCP/IPv4
- TCP/IPv6
- TCP/IP local

Una vez que el servidor esté en ejecución, estará escuchando a la espera de conexiones de clientes en cualquiera de los protocolos anteriormente mencionados.
Esta simultaneidad se logra utilizando procesos que son hijos de nuestro servidor. Mediante fork() evitamos el servidor mono secuencial y cada proceso hijo se encargará de atender un tipo específico de comunicación.

Este servidor se encargará de gestionar la conexión de cada cliente. A su vez brindará respuesta a los clientes en caso de éxito como también en las fallas que puedan ocurrir.

## Clientes

Los clientes son de 3 tipos, cada uno usará un tipo de familia de socket mencionado y podrá
ser instanciado N veces.
Para definir el tamaño maximo de BACKLOG utilice el comando _sysctl net.core.somaxconn_ el cual me devuelve un valor 4096. Este maximo es indicado por el SO y son las conexiones que puede controlar de manera eficiente. Se dicidio estable el limite del backlog en 4097.

Cuando la conexión cliente-servidor resulte exitosa, se notificará al usuario mediante un mensaje en su propia pantalla.

Al tener 3 tipos de clientes se optó para que usen la siguiente familia de socket para
comunicarse con el servidor:

- TCP/IPv4 —> CLIENT A
- TCP/IPv6 —> CLIENT B
- TCP/IP local —> CLIENT C

## Running

**Cliente A:** Este cliente interactúa con journalctl. Cuando se establece la comunicación tendrá una CLI en la que pueda ingresar comandos como por ejemplo: _journalctl -n 2_

El servidor al recibir este comando ejecutará el mismo y le enviará al cliente la salida en formato JSON. A su vez el servidor enviara el checksum de los bytes enviados del JSON en cuestion. Se calcula un checksum CRC32  a partir de la funcion _crc32()_disponible en la libreria zlib.h.
Se hace uso de esta funcion ya que la utilizaremos tambien a la libreria en el cliente B.

El CRC32 es un algoritmo de suma de verificación de datos que se utiliza para detectar cambios accidentales en los datos durante la transmisión. El algoritmo toma una secuencia de datos y genera un valor de 32 bits que se llama CRC (Cyclic Redundancy Check). Este valor es enviado al cliente y este mismo tambien realiza el calculo CRC32 y compara con el recibido. 

Si el checksum calculado en el cliente no coincide con el enviado del servidor, se indicara la falla y no se se vera el resultado del comando en el cliente.

Ademas escribirá con systemlog un registro de la comunicación con el cliente. Este registro se podrá evidenciar ejecutando el comando **journalctl -t server.log** al finalizar la ejecución.

**Ejemplo de input correcto e incorrecto:**

![clientA1](img/clientA1.png)

En este caso si el cliente A ingrese un comando invalido el servidor devuelve el código 404 en formato JSON.

![clientA2](img/clientA2.png)

Una vez finalizada la ejecución podremos ejecutar en nuestra terminal journalctl -t server.log y ver los registros de la comunicación:

![clientA3](img/clientA3.png)

**Cliente B:** Este tipo de cliente, al igual que el cliente A, interactúa con journalctl. Cuando
se establece la comunicación tendrá una CLI en la que pueda ingresar comandos como por ejemplo: _journalctl -n 2_

El servidor al recibir este comando ejecutará el mismo, pero en este caso guardará la salida del comando en un file _.zip_ . El servidor intentara enviar el zip via socket, el cual el cliente en cada interaccion con la CLI obtendra  el archivo como respuesta por parte del servidor. Al existir la posibilidad de que haya muchos clientes de este tipo, el nombre del file que recibe sera clientePID.zip siendo PID el resultado de _getpid()_ del cliente.

Ademas se realiza el **checksum** de lo enviado por parte del servidor.
Cuando se envia el .zip, el servidor tambien calcula un checksum CRC32  a partir de la funcion _crc32()_disponible en la libreria zlib.h utilizada previamente para generar el zip en cuestion.


En este caso, el cliente utiliza el algoritmo CRC32 para calcular el checksum del archivo que recibe del servidor  que es utilizado como checksum para verificar si el archivo ha sido alterado durante la transmisión.

Si el input del cliente es incorrecto se le indica al igual que cliente A una respuesta con el codigo 404 por parte del servidor.

![clientB1](img/clientB1.png)

**Cliente C:** Este tipo de cliente posee una CLI para enviar mensajes del tipo string al servidor. Podrá enviar cualquier mensaje que desee ya que no hay ningún tipo de restricción para este tipo de cliente.

El servidor mostrara en su pantalla el mensaje recibido con la fecha y el pid del cliente en formato JSON.
El cliente por otra parte recibirá como respuesta a todos sus mensajes un informe con la memoria libre y load avg por parte del servidor.Esta información es obtenida en el servidor en _/proc/meminfo_ y _/proc/loadavg_ este último contiene información de promedios de carga del sistema, que nos muestra la demanda de subprocesos (tareas) que se están ejecutando.
Esto corresponde a la carga de la CPU al minuto, a los 5 minutos y a los 15 minutos.

A su vez el servidor enviara el checksum de los bytes enviados del JSON en cuestion. Se calcula un checksum CRC32  a partir de la funcion _crc32()_disponible en la libreria zlib.h. 
Si el checksum calculado en el cliente no coincide con el enviado del servidor, se indicara la falla y no se se vera el resultado del comando en el cliente.

![clientC](img/clientC.png)

En caso de que el cliente desee finalizar la comunicacion podra hacerlo enviando un mensaje de EXIT. De esta forma este cliente finaliza la conexion con el servidor y finaliza su ejecucion. 

El server cuando recibe una señal CTRL-C para finalizar su ejecucion. En caso de recibir esta señal utilizando mencanimos de señales que nos ofrece C, podremos eliminar los recursos usados en una funcion _sigintHandler_ asociada al recbir la señal SIGINT.

**Ejecución con varios procesos clientes:** Para finalizar se puede instanciar varios tipos de cliente y se puede verificar como el servidor puede atender mediante socket varios clientes en simultáneo.

![socket1](img/socket1.png)

![socket2](img/socket2.png)



## Conclusion

El objetivo de este laboratorio es evidenciar los mecanismos de IPC con sockets y como nos permiten a los procesos intercambiar información, en este caso utilizando una arquitectura cliente-servidor.
Todo este conjunto de mecanismos son sumamente útiles en todo proyecto y es lo que motiva el presente trabajo.

A su vez como se puede utilzar procesos hijos en el servidor para evitar un servidor secuencial y que este mismo pueda intercambiar informacion por lass 3 familias de sockets elegidos para este trabajo.

El presente trabajo a pesar de las complicaciones presentadas como el envío de un file comprimido mediante un socket, me permitió comprender cómo hacer uso de sockets basados en conexion para mantener comunicación entre diferentes procesos como también cómo interactuar con archivos de log del sistema o poder mediante una conexión CLI al servidor, poder ejecutar comandos en el del tipo journalctl y recibir desde el lado del cliente información del sistema del servidor.
