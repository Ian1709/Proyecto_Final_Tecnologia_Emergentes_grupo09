# Estación virtual de temperatura y humedad — Grupo 9

Proyecto ESP32 con sensor DHT22, simulable en Wokwi desde Visual Studio Code. Lee temperatura y humedad, muestra cada lectura en el monitor serial, evalúa dos umbrales de temperatura y envía un mensaje JSON mediante MQTT.

## Requisitos

- Visual Studio Code
- Extensión **PlatformIO IDE**
- Extensión **Wokwi Simulator** para VS Code
- Cuenta de Wokwi y la extensión configurada con su token

## Archivos del proyecto

- `platformio.ini`: placa ESP32, velocidad serial y bibliotecas.
- `src/main.cpp`: lectura, evaluación de estado y publicación MQTT.
- `diagram.json`: circuito ESP32 + DHT22.
- `wokwi.toml`: rutas al firmware compilado para Wokwi.

## Ejecutar la simulación

1. Clona y abre este repositorio en Visual Studio Code.
2. Espera a que PlatformIO instale las dependencias y selecciona el entorno `esp32dev`.
3. Compila el firmware con **PlatformIO: Build**.
4. Abre `diagram.json` y ejecuta **Wokwi: Start Simulator** (o usa el botón de inicio de Wokwi).
5. Abre el monitor serial a **115200 baudios**. La red simulada `Wokwi-GUEST` conecta automáticamente.

Si Wokwi no encuentra el firmware, compila primero desde PlatformIO para generar `.pio/build/esp32dev/firmware.elf` y `.pio/build/esp32dev/firmware.bin`.

## Umbrales y lecturas

Los valores están al inicio de `src/main.cpp`:

```cpp
constexpr float LOWER_TEMP_THRESHOLD_C = 18.0;
constexpr float UPPER_TEMP_THRESHOLD_C = 30.0;
```

El estado es `NORMAL` cuando la temperatura está entre ambos valores, inclusive. Por debajo del mínimo o por encima del máximo es `ALERTA`. El sensor se lee cada 5 segundos; se publica cada 15 segundos.

En Wokwi, selecciona el DHT22 y cambia sus controles de temperatura y humedad para observar cómo varían las lecturas y el estado.

## Ver los mensajes MQTT

- Broker público: `broker.hivemq.com`, puerto `1883` (MQTT sin TLS).
- Tema: `grupo09/estacion-temperatura-humedad`.
- Formato: JSON con temperatura, humedad, estado y los dos umbrales.

Conéctate a ese broker desde un cliente MQTT como MQTT Explorer y suscríbete al tema indicado. El monitor serial también muestra cada publicación confirmada por el cliente MQTT. El broker es público: usa este tema solo para la demostración académica, ya que otros usuarios pueden leer o publicar en temas públicos.

## Cableado

El diagrama conecta VCC del DHT22 a 3V3, GND a tierra y SDA/DATA al GPIO 15 del ESP32. El circuito está definido en `diagram.json`.
