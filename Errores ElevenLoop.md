`EventLoop`, CGI y `Network`

| Prioridad | Estado | Hallazgo |
|---|---|---|
| **Alta** | **Resuelto** | **Envío de respuesta con `POLLOUT`.** `EventLoop::sendWithPoll()` mantiene el buffer y el offset entre escrituras. Conserva el indicador de cierre antes de limpiar el buffer y cierra el cliente si `send()` devuelve `<= 0`; `MSG_NOSIGNAL` evita terminar el servidor por `SIGPIPE` en Linux. |
| **Alta** | **Resuelto** | **Integración CGI con el `poll()` principal.** `Routing` prepara `CgiRequest`; `EventLoop` conserva un `Cgi` por cliente, agrega sus pipes al conjunto de descriptores del `poll()` principal, despacha `onReadable()`/`onWritable()` y revisa el timeout en intervalos de 100 ms. Al completar, usa la respuesta CGI como buffer normal de cliente y la envía con `POLLOUT`. `runCgi()` permanece como helper de pruebas aisladas, no en la ruta del servidor. |
| **Media** | **Resuelto: se elimina el estado de clientes cerrados.** `EventLoop::closeClientFd()` quita el descriptor del poll y borra el `ClientRequest`; también destruye cualquier CGI asociado a ese cliente. |
| **Media** | **Un error recuperable de `accept()` puede tumbar el servidor.** `EventLoopPoll.cpp:60` lanza una excepción ante cualquier error. En un socket no bloqueante, `EAGAIN` puede ocurrir aunque `poll()` haya señalado actividad; `EINTR` también debería tratarse sin salir del servidor. |
| **Media** | **La propiedad de los sockets no está definida.** `main.cpp:21` crea `NetworkManage`, que luego se copia al EventLoop en `main.cpp:25`. Además, `NetworkManage.cpp:41` devuelve copias de los sockets. Como los destructores no cierran los FD (`ListeningSocket.cpp:32`), se evita un doble cierre por ahora, pero tampoco hay cierre explícito ni limpieza si falla la inicialización. Conviene definir un único dueño de cada socket antes de añadir cierres. |
| **Baja** | **Se copia el vector de sockets una vez al inicializar el poll.** `EventLoop::createPoll()` recibe `getSockets()` por valor. No se repite por descriptor como antes, pero `NetworkManage` podría exponer una referencia constante para evitar esa copia única. |

Prueba de integración realizada con `config_files/standard.config`:

- `GET /cgi-bin/hello.py` devuelve `200` y el cuerpo HTML del script.
- `POST /cgi-bin/echo.py` devuelve el body enviado por la pipe de entrada CGI.
- Mientras `GET /cgi-bin/hang.py` está activo, `GET /` responde `200`; el CGI termina en `504` por timeout.
