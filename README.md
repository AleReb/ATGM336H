# ATGM336H GPS Debug Monitor

Este proyecto es un monitor de depuración para el módulo GPS ATGM336H conectado a un ESP32. El código lee las sentencias NMEA del GPS a través de la comunicación serial, las analiza y muestra información de depuración en el monitor serial cada 2 segundos.

## Funcionalidades

- **Lectura de datos GPS**: Recibe datos NMEA del módulo GPS vía UART.
- **Análisis de sentencias**: Procesa sentencias RMC, GGA, ZDA y TXT para extraer información relevante.
- **Información de depuración**: Muestra en el monitor serial:
  - Estado de la UART
  - Bytes y líneas recibidas
  - Tipos de sentencias vistas
  - Hora y fecha UTC
  - Estado del fix GPS
  - Número de satélites
  - HDOP (Dilución Horizontal de Precisión)
  - Estado de la antena
  - Últimas líneas de sentencias NMEA

## Requisitos de Hardware

- ESP32 (o placa compatible)
- Módulo GPS ATGM336H
- Conexiones:
  - ESP32 RX (pin 4) <- GPS TX
  - ESP32 TX (pin 2) -> GPS RX
  - GND y alimentación (según especificaciones del módulo)

## Requisitos de Software

- Arduino IDE
- Biblioteca Arduino.h (incluida por defecto)

## Instalación

1. Clona o descarga este repositorio.
2. Abre el archivo `ATGM336H.ino` en Arduino IDE.
3. Selecciona la placa ESP32 en Herramientas > Placa.
4. Configura el puerto serial correcto.
5. Sube el código a tu ESP32.

## Uso

1. Conecta el módulo GPS ATGM336H al ESP32 según las conexiones especificadas.
2. Alimenta el módulo GPS.
3. Abre el monitor serial en Arduino IDE (115200 baudios).
4. El código comenzará a mostrar información de depuración cada 2 segundos.

## Notas

- El código espera datos NMEA a 9600 baudios.
- Si no se reciben datos en 3 segundos, se muestra una advertencia.
- Las sentencias NMEA deben comenzar con '$' para ser procesadas.

## Licencia

Este proyecto está bajo la licencia MIT. Consulta el archivo LICENSE para más detalles.

## Contribuciones

Las contribuciones son bienvenidas. Por favor, abre un issue o envía un pull request.</content>
<parameter name="filePath">c:\Users\Ale\Documents\Arduino\ATGM336H\README.md