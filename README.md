# SafeLink

## Descripción del proyecto
SafeLink es un sistema de teleasistencia basado en tecnología IoT que permite detectar caídas y generar alertas automáticas.

## Tecnologías utilizadas
- ESP32
- Arduino IDE
- MQTT
- Mosquitto
- Node-RED
- Telegram
- WireGuard

## Funcionamiento
El ESP32 detecta eventos y envía la información mediante MQTT al servidor. Node-RED procesa los mensajes y envía notificaciones mediante Telegram.

## Requisitos
- ESP32
- Arduino IDE
- Broker Mosquitto
- Node-RED

## Pruebas realizadas
- Envío de mensajes MQTT.
- Verificación de alertas.
- Pruebas de comunicación con el servidor.

## Fuentes de información
- https://github.com
- https://www.arduino.cc
- https://nodered.org
- https://mosquitto.org
