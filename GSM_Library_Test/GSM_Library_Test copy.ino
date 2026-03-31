#include <SoftwareSerial.h>

// SoftwareSerial object for communication with SIM900
SoftwareSerial gprsShield(8, 9); // RX, TX

// ============================================================================
// APN CONFIGURATION - TRY THESE ONE BY ONE
// ============================================================================
// Uncomment ONE of these based on your carrier, or add your own:

// const char* apn = "internet";              // Generic (try this first)
const char* apn = "internet.mtn";       // MTN Cyprus/Africa
// const char* apn = "internet.vodafone";  // Vodafone
// const char* apn = "cytamobile-internet"; // Cyta Mobile Cyprus

const char* url = "http://webhook.site/12be25a5-918b-455b-b19b-67cfaed77151/";

void setup() {
  Serial.begin(9600);
  
  Serial.println(F("===== GSM HTTP GET TEST ====="));
  Serial.println(F("Auto-detecting baud rate...\n"));
  
  int baudRates[] = {9600, 19200, 38400, 57600, 115200};
  bool moduleFound = false;
  
  for (int i = 0; i < 5; i++) {
    Serial.print(F("Trying "));
    Serial.print(baudRates[i]);
    Serial.println(F(" baud..."));
    
    gprsShield.begin(baudRates[i]);
    delay(500);
    
    for (int attempt = 0; attempt < 3; attempt++) {
      gprsShield.println(F("AT"));
      delay(500);
      
      bool gotOK = false;
      unsigned long start = millis();
      while (millis() - start < 1000) {
        if (gprsShield.available()) {
          char c = gprsShield.read();
          if (c == 'O') {
            delay(10);
            if (gprsShield.read() == 'K') {
              gotOK = true;
              break;
            }
          }
        }
      }
      
      if (gotOK) {
        Serial.print(F("*** FOUND at "));
        Serial.print(baudRates[i]);
        Serial.println(F(" baud ***\n"));
        moduleFound = true;
        break;
      }
    }
    
    if (moduleFound) break;
    Serial.println(F("  No response."));
  }
  
  if (!moduleFound) {
    Serial.println(F("\n*** ERROR: Module not responding! ***"));
    Serial.println(F("Check power & wiring"));
    while (1);
  }
  
  delay(1000);
  Serial.println(F("--- DIAGNOSTICS ---"));
  sendCommand("AT");
  sendCommand("AT+CPIN?");
  sendCommand("AT+CSQ");
  
  Serial.print(F("APN: "));
  Serial.println(apn);
  Serial.println(F("\n===== READY =====\n"));
}

void loop() {
  Serial.println(F("\n========== GET REQUEST =========="));
  sendGetRequest();
  Serial.println(F("=================================\n"));
  delay(2000);
}

void sendGetRequest() {
  sendCommand("AT+CIPSHUT");
  delay(1000);
  
  sendCommand("AT+SAPBR=0,1");
  delay(1000);
  
  sendCommand("AT+SAPBR=3,1,\"Contype\",\"GPRS\"");
  delay(500);
  
  // Build APN command in buffer
  char apnCmd[60];
  strcpy(apnCmd, "AT+SAPBR=3,1,\"APN\",\"");
  strcat(apnCmd, apn);
  strcat(apnCmd, "\"");
  sendCommand(apnCmd);
  delay(500);
  
  Serial.println(F("[Opening GPRS...]"));
  sendCommand("AT+SAPBR=1,1");
  delay(5000);
  
  sendCommand("AT+SAPBR=2,1");
  delay(1000);
  
  sendCommand("AT+HTTPINIT");
  delay(1000);
  
  sendCommand("AT+HTTPPARA=\"CID\",1");
  delay(500);
  
  // Build URL command in buffer
  char urlCmd[100];
  strcpy(urlCmd, "AT+HTTPPARA=\"URL\",\"");
  strcat(urlCmd, url);
  strcat(urlCmd, "\"");
  sendCommand(urlCmd);
  delay(500);
  
  Serial.println(F("[Sending GET...]"));
  sendCommand("AT+HTTPACTION=0");
  delay(8000);
  
  sendCommand("AT+HTTPREAD");
  delay(1000);
  
  sendCommand("AT+HTTPTERM");
  delay(1000);
  
  sendCommand("AT+SAPBR=0,1");
  delay(1000);
}



void sendCommand(const char* command) {
  Serial.print(F(">> "));
  Serial.println(command);
  
  gprsShield.println(command);
  delay(300);
  ShowSerialData();
}

void ShowSerialData() {
  unsigned long startTime = millis();
  bool gotData = false;
  
  while (millis() - startTime < 1500) {
    if (gprsShield.available()) {
      char c = gprsShield.read();
      Serial.write(c);
      gotData = true;
    }
    if (gotData && !gprsShield.available()) {
      delay(50);
      if (!gprsShield.available()) break;
    }
  }
  
  if (!gotData) {
    Serial.println(F("(no response)"));
  }
  Serial.println();
}