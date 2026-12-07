# ESP32-Wifi-Mic
A vibe coded wireless audio streamer
Un microfono inalambrico que transmite por Wifi a una instancia de Ffmpeg.

## Disclaimer
No tengo muchos conocimientos de C++, pero este pequeño proyecto fue una creacion casi completa de Gemini, ya que necesitaba el codigo rapido, y cumplio.

## El funcionamiento 
Basicamente el ESP32-S3, emparejado con un microfono I2S. se conecta a una red Wifi (que se puede configurar sin reprogramar el Board), y transmite una serie de paquetes de datos en forma de audio que una instancia en Windows (o linux, si se quiere) de ffmpeg guarda, normaliza y convierte en mp3, guardando cada 10 minutos o hasta que corte el ESP32.
Para darle mayor autonomía, se creo una tarea de inicio en Windows para correr el “servidor” en silencio.
## Referencia de Led RGB
• Rojo: Buscando y conectando al Wi-Fi guardado.
• Amarillo: Modo configuración abierto (conéctate desde el celular a la red Wi-Fi ESP32-Mic-Setup).
• Verde: Todo listo, enviando audio a la IP configurada.
• Azul: Recibiendo actualización de código vía ArduinoOTA.
## Requiere
La libreria [‘WiFiManager.h’](https://github.com/tzapu/WiFiManager)de [tzapu](https://github.com/tzapu)
