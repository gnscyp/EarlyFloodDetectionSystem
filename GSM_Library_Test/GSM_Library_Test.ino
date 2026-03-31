/*
 * ============================================================================
 * GSM900 - Send SMS Every 30 Seconds
 * ============================================================================
 * 
 * HARDWARE:
 * - GSM Module RX → Arduino Pin 9
 * - GSM Module TX → Arduino Pin 8
 * - 5V 2A external power supply
 * - Antenna connected
 * - SIM card inserted (PIN disabled)
 * 
 * SERIAL MONITOR: Set to 9600 baud
 * ============================================================================
 */

#include <SoftwareSerial.h>

// GSM module connected to Arduino pins 8 (TX) and 9 (RX)
SoftwareSerial gsmSerial(8, 9); // RX, TX

const char* phoneNumber = "+35796376884"; // Replace with your phone number
const unsigned long interval = 30000; // 30 seconds in milliseconds
unsigned long previousMillis = 0;
int messageCount = 0;

void setup() {
  // Start serial communication with computer (for debugging)
  Serial.begin(9600);
  
  // Start serial communication with GSM module
  gsmSerial.begin(9600);
  
  Serial.println("Initializing GSM module...");
  delay(1000);
  
  // Test GSM module
  gsmSerial.println("AT");
  delay(1000);
  
  // Set SMS mode to text
  gsmSerial.println("AT+CMGF=1");
  delay(1000);
  
  Serial.println("GSM module ready!");
  Serial.println("Sending SMS every 30 seconds...");
}

void loop() {
  unsigned long currentMillis = millis();
  
  // Send SMS every 30 seconds
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    messageCount++;
    
    sendSMS(phoneNumber, "Test message #" + String(messageCount));
  }
  
  // Print any response from GSM module
  if (gsmSerial.available()) {
    Serial.write(gsmSerial.read());
  }
}

void sendSMS(const char* number, String message) {
  Serial.println("Sending SMS...");
  
  // Set SMS format to text mode
  gsmSerial.println("AT+CMGF=1");
  delay(1000);
  
  // Set phone number
  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(number);
  gsmSerial.println("\"");
  delay(1000);
  
  // Send message content
  gsmSerial.print(message);
  delay(100);
  
  // Send Ctrl+Z to indicate end of message
  gsmSerial.write(26);
  delay(1000);
  
  Serial.println("SMS sent!");
}
