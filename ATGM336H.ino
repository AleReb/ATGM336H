#include <Arduino.h>

HardwareSerial GPSserial(1);

static const int GPS_RX_PIN = 4;   // ESP32 RX <- GPS TX
static const int GPS_TX_PIN = 2;   // ESP32 TX -> GPS RX
static const uint32_t GPS_BAUD = 9600;

static char lineBuffer[160];
static int lineIndex = 0;

bool gpsUartActive = false;
bool gpsAnySentenceReceived = false;
bool gpsRmcSeen = false;
bool gpsGgaSeen = false;
bool gpsZdaSeen = false;
bool gpsTxtSeen = false;
bool gpsFixValid = false;
bool gpsTimePresent = false;
bool gpsDatePresent = false;
bool gpsAntennaOpen = false;

unsigned long lastByteMs = 0;
unsigned long lastReportMs = 0;
unsigned long totalBytes = 0;
unsigned long totalLines = 0;
unsigned long totalOverflow = 0;

String lastSentenceType = "";
String lastRmcLine = "";
String lastGgaLine = "";
String lastTxtLine = "";
String lastUtcTime = "";
String lastUtcDate = "";
String lastFixStatus = "";
String lastSatellites = "";
String lastHdop = "";

bool splitCsvFields(const String &line, String fields[], int maxFields, int &fieldCount) {
  fieldCount = 0;
  int start = 0;

  for (int i = 0; i <= line.length(); i++) {
    if (i == line.length() || line[i] == ',') {
      if (fieldCount < maxFields) {
        fields[fieldCount] = line.substring(start, i);
        fieldCount++;
      }
      start = i + 1;
    }
  }

  return fieldCount > 0;
}

void parseRmc(const String &s) {
  String fields[20];
  int count = 0;

  gpsRmcSeen = true;
  lastRmcLine = s;

  if (!splitCsvFields(s, fields, 20, count)) {
    return;
  }

  if (count < 10) {
    return;
  }

  lastUtcTime = "";
  lastUtcDate = "";
  lastFixStatus = "";
  gpsTimePresent = false;
  gpsDatePresent = false;
  gpsFixValid = false;

  if (fields[1].length() >= 6) {
    lastUtcTime =
      fields[1].substring(0, 2) + ":" +
      fields[1].substring(2, 4) + ":" +
      fields[1].substring(4, 6);

    if (fields[1].length() > 6) {
      lastUtcTime += fields[1].substring(6);
    }

    gpsTimePresent = true;
  }

  if (fields[2].length() > 0) {
    lastFixStatus = fields[2];
    gpsFixValid = (fields[2] == "A");
  }

  if (fields[9].length() == 6) {
    lastUtcDate =
      fields[9].substring(0, 2) + "/" +
      fields[9].substring(2, 4) + "/20" +
      fields[9].substring(4, 6);

    gpsDatePresent = true;
  }
}

void parseGga(const String &s) {
  String fields[20];
  int count = 0;

  gpsGgaSeen = true;
  lastGgaLine = s;

  if (!splitCsvFields(s, fields, 20, count)) {
    return;
  }

  if (count < 9) {
    return;
  }

  // GGA:
  // field[6] = fix quality
  // field[7] = satellites
  // field[8] = hdop

  lastSatellites = fields[7];
  lastHdop = fields[8];

  if (fields[6].length() > 0 && fields[6] != "0") {
    gpsFixValid = true;
  }
}

void parseTxt(const String &s) {
  gpsTxtSeen = true;
  lastTxtLine = s;

  if (s.indexOf("ANTENNA OPEN") >= 0) {
    gpsAntennaOpen = true;
  }
}

void parseZda(const String &s) {
  String fields[10];
  int count = 0;

  gpsZdaSeen = true;

  if (!splitCsvFields(s, fields, 10, count)) {
    return;
  }

  // ZDA: $GNZDA,time,dd,mm,yyyy,xx,yy
  if (count >= 5) {
    if (fields[1].length() >= 6) {
      lastUtcTime =
        fields[1].substring(0, 2) + ":" +
        fields[1].substring(2, 4) + ":" +
        fields[1].substring(4, 6);

      if (fields[1].length() > 6) {
        lastUtcTime += fields[1].substring(6);
      }

      gpsTimePresent = true;
    }

    if (fields[2].length() > 0 && fields[3].length() > 0 && fields[4].length() > 0) {
      lastUtcDate = fields[2] + "/" + fields[3] + "/" + fields[4];
      gpsDatePresent = true;
    }
  }
}

void processLine(const char *rawLine) {
  String s = String(rawLine);
  s.trim();

  if (s.length() == 0) {
    return;
  }

  if (!s.startsWith("$")) {
    return;
  }

  gpsAnySentenceReceived = true;
  totalLines++;

  if (s.length() >= 6) {
    lastSentenceType = s.substring(0, 6);
  } else {
    lastSentenceType = s;
  }

  if (s.startsWith("$GNRMC") || s.startsWith("$GPRMC")) {
    parseRmc(s);
  } else if (s.startsWith("$GNGGA") || s.startsWith("$GPGGA")) {
    parseGga(s);
  } else if (s.startsWith("$GNTXT") || s.startsWith("$GPTXT")) {
    parseTxt(s);
  } else if (s.startsWith("$GNZDA") || s.startsWith("$GPZDA")) {
    parseZda(s);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("GPS debug monitor starting...");

  GPSserial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  gpsUartActive = true;

  Serial.print("GPS UART active on RX=");
  Serial.print(GPS_RX_PIN);
  Serial.print(" TX=");
  Serial.print(GPS_TX_PIN);
  Serial.print(" baud=");
  Serial.println(GPS_BAUD);

  Serial.println("Waiting for NMEA data...");
}

void loop() {
  while (GPSserial.available()) {
    char c = GPSserial.read();
    totalBytes++;
    lastByteMs = millis();

    if (c == '\n') {
      lineBuffer[lineIndex] = '\0';
      processLine(lineBuffer);
      lineIndex = 0;
    } else if (c != '\r') {
      if (lineIndex < (int)sizeof(lineBuffer) - 1) {
        lineBuffer[lineIndex++] = c;
      } else {
        totalOverflow++;
        lineIndex = 0;
      }
    }
  }

  if (millis() - lastReportMs >= 2000) {
    lastReportMs = millis();

    Serial.println("----- GPS DEBUG STATUS -----");

    Serial.print("UART active: ");
    Serial.println(gpsUartActive ? "YES" : "NO");

    Serial.print("Bytes received: ");
    Serial.println(totalBytes);

    Serial.print("Total lines: ");
    Serial.println(totalLines);

    Serial.print("Buffer overflow events: ");
    Serial.println(totalOverflow);

    Serial.print("Any NMEA sentence received: ");
    Serial.println(gpsAnySentenceReceived ? "YES" : "NO");

    Serial.print("Last sentence type: ");
    if (lastSentenceType.length() > 0) {
      Serial.println(lastSentenceType);
    } else {
      Serial.println("NONE");
    }

    if (millis() - lastByteMs > 3000) {
      Serial.println("Warning: no GPS bytes received in the last 3 seconds.");
    }

    Serial.print("RMC seen: ");
    Serial.println(gpsRmcSeen ? "YES" : "NO");

    Serial.print("GGA seen: ");
    Serial.println(gpsGgaSeen ? "YES" : "NO");

    Serial.print("ZDA seen: ");
    Serial.println(gpsZdaSeen ? "YES" : "NO");

    Serial.print("TXT seen: ");
    Serial.println(gpsTxtSeen ? "YES" : "NO");

    Serial.print("Time present: ");
    Serial.println(gpsTimePresent ? "YES" : "NO");

    if (gpsTimePresent) {
      Serial.print("UTC time: ");
      Serial.println(lastUtcTime);
    }

    Serial.print("Date present: ");
    Serial.println(gpsDatePresent ? "YES" : "NO");

    if (gpsDatePresent) {
      Serial.print("UTC date: ");
      Serial.println(lastUtcDate);
    }

    Serial.print("Fix valid: ");
    Serial.println(gpsFixValid ? "YES" : "NO");

    Serial.print("Fix status from RMC: ");
    if (lastFixStatus.length() > 0) {
      Serial.println(lastFixStatus);
    } else {
      Serial.println("EMPTY");
    }

    Serial.print("Satellites from GGA: ");
    if (lastSatellites.length() > 0) {
      Serial.println(lastSatellites);
    } else {
      Serial.println("EMPTY");
    }

    Serial.print("HDOP from GGA: ");
    if (lastHdop.length() > 0) {
      Serial.println(lastHdop);
    } else {
      Serial.println("EMPTY");
    }

    Serial.print("Antenna open detected: ");
    Serial.println(gpsAntennaOpen ? "YES" : "NO");

    if (gpsRmcSeen) {
      Serial.println("Last RMC line:");
      Serial.println(lastRmcLine);
    }

    if (gpsGgaSeen) {
      Serial.println("Last GGA line:");
      Serial.println(lastGgaLine);
    }

    if (gpsTxtSeen) {
      Serial.println("Last TXT line:");
      Serial.println(lastTxtLine);
    }

    Serial.println();
  }
}