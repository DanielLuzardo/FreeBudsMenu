# FreeBuds Menu

App independiente de barra de menús para consultar la batería de los HUAWEI FreeBuds SE 2 en macOS. El desplegable muestra ambos auriculares y la última carga comunicada por la caja.

## Compilación y uso

Con las herramientas de línea de comandos de Xcode instaladas, ejecuta desde el repositorio:

```sh
sh build.sh
open FreeBuds.app
```

El script compila, firma localmente y comprueba el lector de mensajes con una captura y una variante corrupta. Cierra cualquier otra copia antes de abrir la aplicación.

Conecta los auriculares al Mac y permite el acceso a Bluetooth. La detección requiere que el nombre contenga «FreeBuds SE 2». Para actualizar la caja deja un auricular dentro con la tapa abierta. Un guion indica una lectura ausente o cero, ya que el dispositivo también puede enviar cero al cerrar la tapa.

La consulta utiliza el canal RFCOMM 1 según las [capturas del protocolo SE 2](https://github.com/ncr/omarchy-headphones/blob/main/PROTOCOL.md). La prueba incluida no verifica la conexión física.
