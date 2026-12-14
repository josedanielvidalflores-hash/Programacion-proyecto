#include <RadioLib.h>
#include <SPI.h>
#include <Wire.h>
#include <U8g2lib.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

#define LORA_SCK    5
#define LORA_MISO   3
#define LORA_MOSI   6
#define LORA_CS     7
#define LORA_DIO1   33
#define LORA_RST    8
#define LORA_BUSY   34

SX1262 radio = new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);

// Variables para el control de secuencia y contadores
bool primerMensajeRecibido = false;
unsigned long ultimoIdRecibido = 0;
unsigned long mensajesValidos = 0;
unsigned long mensajesPerdidos = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(18, 17);
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 15, "Iniciando LoRa...");
  u8g2.sendBuffer();

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);

  int estado = radio.begin(868.0);

  u8g2.clearBuffer();
  if (estado == RADIOLIB_ERR_NONE) {
    Serial.println("Receptor listo y escuchando en 868 MHz...");
    u8g2.drawStr(0, 15, "Receptor Listo");
    u8g2.drawStr(0, 35, "Escuchando 868MHz");
  } else {
    Serial.print("Error al iniciar LoRa en receptor, código: ");
    Serial.println(estado);
    u8g2.drawStr(0, 15, "Error LoRa:");
    u8g2.setCursor(0, 35);
    u8g2.print(estado);
  }
  u8g2.sendBuffer();
}

void loop() {
  String mensaje;
  int estado = radio.receive(mensaje);

  if (estado == RADIOLIB_ERR_NONE) {
    // Convertir el mensaje recibido a un número entero (ID del paquete)
    unsigned long idActual = mensaje.toInt();

    if (!primerMensajeRecibido) {
      // Primer mensaje que sintoniza el receptor
      primerMensajeRecibido = true;
      ultimoIdRecibido = idActual;
      mensajesValidos++;
      Serial.println("--------------------------------");
      Serial.print("¡Primer mensaje recibido!: ");
      Serial.println(idActual);
      Serial.println("Secuencia inicializada.");
      Serial.println("--------------------------------");
    } else {
      // Comprobación de saltos en la secuencia
      if (idActual > ultimoIdRecibido + 1) {
        unsigned long perdidosEnSalto = idActual - ultimoIdRecibido - 1;
        mensajesPerdidos += perdidosEnSalto;
        mensajesValidos++;

        Serial.println("--------------------------------");
        Serial.print("¡Alerta! Mensajes perdidos detectados: ");
        Serial.println(perdidosEnSalto);
        Serial.print("Mensaje recibido: ");
        Serial.println(idActual);
        Serial.println("--------------------------------");
        
        ultimoIdRecibido = idActual;
      } 
      else if (idActual == ultimoIdRecibido) {
        // Mensaje duplicado (opcionalmente manejado)
        Serial.println("Aviso: Mensaje duplicado recibido.");
      } 
      else if (idActual < ultimoIdRecibido) {
        // Posible reinicio del emisor detectado
        Serial.println("--------------------------------");
        Serial.println("Aviso: ID menor al anterior (¿Emisor reiniciado?)");
        Serial.print("Mensaje recibido: ");
        Serial.println(idActual);
        Serial.println("--------------------------------");
        // Reiniciamos la referencia de secuencia de forma segura
        ultimoIdRecibido = idActual;
        mensajesValidos++;
      } 
      else {
        // Secuencia correcta (idActual == ultimoIdRecibido + 1)
        mensajesValidos++;
        ultimoIdRecibido = idActual;
        
        Serial.println("--------------------------------");
        Serial.print("¡Mensaje recibido correctamente!: ");
        Serial.println(idActual);
        Serial.println("--------------------------------");
      }
    }

    // Cálculo del porcentaje de pérdida
    unsigned long totalEsperado = mensajesValidos + mensajesPerdidos;
    float porcentajePerdida = 0.0;
    if (totalEsperado > 0) {
      porcentajePerdida = ((float)mensajesPerdidos / totalEsperado) * 100.0;
    }

    // Salida por monitor serie de los contadores requeridos
    Serial.print("Válidos: "); Serial.print(mensajesValidos);
    Serial.print(" | Perdidos: "); Serial.print(mensajesPerdidos);
    Serial.print(" | % Pérdida: "); Serial.println(porcentajePerdida, 1);

    // Actualización de la pantalla OLED
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB08_tr);
    u8g2.drawStr(0, 10, "Estado Comunicacion");
    
    char bufferMsg[32];
    snprintf(bufferMsg, sizeof(bufferMsg), "Ult. Msg: %lu", idActual);
    u8g2.drawStr(0, 25, bufferMsg);

    char bufferPerdidos[32];
    snprintf(bufferPerdidos, sizeof(bufferPerdidos), "Perdidos: %lu", mensajesPerdidos);
    u8g2.drawStr(0, 40, bufferPerdidos);

    char bufferPorcentaje[32];
    snprintf(bufferPorcentaje, sizeof(bufferPorcentaje), "Fallos: %.1f %%", porcentajePerdida);
    u8g2.drawStr(0, 55, bufferPorcentaje);

    u8g2.sendBuffer();

  } else if (estado == RADIOLIB_ERR_RX_TIMEOUT) {
    // Normal si vence el tiempo de escucha
  } else {
    Serial.print("Error en la recepción, código: ");
    Serial.println(estado);
  }
}

