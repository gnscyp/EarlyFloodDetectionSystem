/*
 * ============================================================================
 * MULTI-SENSOR WATER MONITORING SYSTEM WITH HTTP POST + JSON
 * ============================================================================
 * 
 * HARDWARE CONNECTIONS:
 * ----------------------
 * - DS18B20 Temperature Sensor: Data pin → Arduino pin 2 (requires 4.7kΩ pull-up)
 * - SEN0313 Ultrasonic Sensor: RX → pin 11, TX → pin 10 (SoftwareSerial)
 * - Grove Water Detection Sensor: Signal → Analog pin A0
 * - Water Flow Rate Sensor: Signal → Digital pin 3 (interrupt-capable pin)
 * - GSM Module (SIM900): RX → pin 8, TX → pin 9 (SoftwareSerial)
 * 
 * SYSTEM FEATURES:
 * ----------------
 * ✓ Temperature monitoring in Celsius (DS18B20 waterproof sensor)
 * ✓ Non-contact distance measurement in cm (ultrasonic ranging)
 * ✓ Water presence detection (1=water detected, 0=dry condition)
 * ✓ Real-time flow rate measurement in liters per minute
 * ✓ HTTP POST requests with JSON body to send sensor data to cloud
 * ✓ Auto-baud detection for GSM module
 * ✓ Memory-optimized code (no String objects)
 * 
 * Author: Arduino Water Monitoring System
 * Version: 3.0 - HTTP POST with JSON
 * ============================================================================
 */

// ============================================================================
// LIBRARY INCLUDES
// ============================================================================
#include <SoftwareSerial.h>     // Enables serial communication on digital pins
#include <OneWire.h>            // Protocol library for DS18B20 temperature sensor
#include <DallasTemperature.h>  // High-level functions for DS18B20 operations

// ============================================================================
// PIN CONFIGURATION
// ============================================================================
#define TEMP_SENSOR_PIN 2       // DS18B20 data pin (requires pull-up resistor)
#define ULTRASONIC_RX_PIN 11    // SEN0313 receive pin (Arduino ← Sensor)
#define ULTRASONIC_TX_PIN 10    // SEN0313 transmit pin (Arduino → Sensor)
#define WATER_SENSOR_PIN A0     // Grove water sensor analog input
#define FLOW_SENSOR_PIN 3       // Flow sensor pulse input (interrupt pin)
#define GSM_RX_PIN 8            // GSM module receive pin (Arduino ← GSM)
#define GSM_TX_PIN 9            // GSM module transmit pin (Arduino → GSM)

// ============================================================================
// SENSOR OBJECT INSTANCES
// ============================================================================
OneWire oneWire(TEMP_SENSOR_PIN);                    // OneWire bus instance
DallasTemperature temperatureSensor(&oneWire);       // Temperature sensor controller
SoftwareSerial ultrasonicSerial(ULTRASONIC_RX_PIN, ULTRASONIC_TX_PIN); // Ultrasonic communication
SoftwareSerial gsmSerial(GSM_RX_PIN, GSM_TX_PIN);   // GSM module communication

// ============================================================================
// GLOBAL VARIABLES - ULTRASONIC SENSOR
// ============================================================================
byte ultrasonicData[4];          // Buffer for 4-byte data packet from sensor
float distanceCm;                // Calculated distance in centimeters

// ============================================================================
// GLOBAL VARIABLES - WATER DETECTION SENSOR
// ============================================================================
int waterSensorValue;            // Raw analog reading from water sensor (0-1023)
bool waterDetected;              // Boolean flag: true=water present, false=dry

// ============================================================================
// GLOBAL VARIABLES - FLOW RATE SENSOR
// ============================================================================
volatile int flowPulseCount = 0; // Pulse counter (volatile for interrupt safety)
float flowRate = 0.0;            // Calculated flow rate in liters per minute
unsigned long previousTime = 0;  // Timestamp for flow rate calculation timing

// ============================================================================
// GLOBAL VARIABLES - GSM & HTTP TRANSMISSION
// ============================================================================
const char* apn = "internet.mtn";               // MTN Cyprus APN (WORKING!)
const char* url = "water-sensor-worker.foulidisioannis.workers.dev";  // Shorter URL for SIM900 buffer limit
unsigned long lastHTTPTime = 0;                 // Timestamp of last HTTP request
const unsigned long HTTP_INTERVAL = 30000;      // Send every 30 seconds
char timestamp[25];                             // Buffer for timestamp (YYYY-MM-DD HH:MM:SS+TZ)

// ============================================================================
// SYSTEM CONSTANTS AND CALIBRATION VALUES
// ============================================================================
const unsigned long LOOP_DELAY = 150;              // Main loop delay in milliseconds
const int MIN_DISTANCE_THRESHOLD = 1;              // Minimum valid distance in cm
const byte ULTRASONIC_HEADER = 0xFF;               // Expected first byte in data packet
const int WATER_THRESHOLD = 300;                   // Analog threshold for water detection
const float FLOW_CALIBRATION_FACTOR = 7.5;        // Sensor-specific: pulses per L/min

// ============================================================================
// GSM CONFIGURATION
// ============================================================================
bool ENABLE_GSM = true;                            // Set to false to disable HTTP transmission

// ============================================================================
// SETUP FUNCTION - RUNS ONCE AT STARTUP
// ============================================================================
void setup() {
  // Initialize serial communication for debugging and data output
  Serial.begin(57600);                    // Main serial port for PC communication
  ultrasonicSerial.begin(9600);           // Software serial for ultrasonic sensor 
  gsmSerial.begin(9600);                  // Software serial for GSM module
  
  // Initialize DS18B20 temperature sensor
  temperatureSensor.begin();              // Start temperature sensor library
  
  // Configure water detection sensor pin
  pinMode(WATER_SENSOR_PIN, INPUT);       // Set analog pin as input (default, but explicit)
  
  // Configure flow sensor pin and attach interrupt
  pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP); // Enable internal pull-up resistor
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), flowPulseCounter, FALLING);
  // Interrupt triggers on falling edge of each pulse from flow sensor
  
  // Initialize timing system for flow rate calculations
  previousTime = millis();                // Record startup time
  lastHTTPTime = millis();                // Record startup time for HTTP transmission
  
  // Display startup information
  Serial.println(F("=== WATER MONITORING SYSTEM ==="));
  Serial.println(F("Sensors: Temp | Ultrasonic | Water | Flow | GSM"));
  
  // Initialize GSM module only if enabled
  if (ENABLE_GSM) {
    Serial.println(F("\nInitializing GSM module..."));
    initializeGSM();
  } else {
    Serial.println(F("GSM disabled - set ENABLE_GSM = true"));
  }
  
  Serial.println(F("Starting measurements...\n"));
  delay(2000);                            // Allow sensors to stabilize
}

// ============================================================================
// MAIN LOOP - RUNS CONTINUOUSLY
// ============================================================================
void loop() {
  // CRITICAL: Only listen to ultrasonic sensor during its reading to avoid SoftwareSerial conflicts
  ultrasonicSerial.listen();  // Switch SoftwareSerial focus to ultrasonic sensor
  
  // Read all sensors in sequence
  float temperature = readTemperature();        // Get temperature from DS18B20
  bool distanceValid = readUltrasonicDistance(); // Attempt to read ultrasonic distance
  readWaterSensor();                            // Check water presence status
  calculateFlowRate();                          // Update flow rate calculation
  
  // Output all sensor readings to serial monitor
  displayReadings(temperature, distanceValid);
  
  // Check if it's time to send HTTP POST request
  if (ENABLE_GSM) {
    checkAndSendHTTP(temperature, distanceValid);
    // After HTTP POST, switch back to ultrasonic sensor
    ultrasonicSerial.listen();
  }
  
  // Wait before next measurement cycle
  delay(LOOP_DELAY);                           // Prevents overwhelming the serial output
}

// ============================================================================
// TEMPERATURE SENSOR FUNCTIONS
// ============================================================================

/**
 * Read temperature from DS18B20 waterproof sensor
 * 
 * The DS18B20 is a digital temperature sensor that communicates over OneWire protocol.
 * It provides high accuracy (±0.5°C) and can operate in harsh environments.
 * 
 * Note: -127°C indicates sensor not detected - check wiring and 4.7kΩ pull-up resistor
 * 
 * @return float - Temperature in Celsius degrees (-127°C if sensor not found)
 */
float readTemperature() {
  temperatureSensor.requestTemperatures();     // Initiate temperature conversion
  float temp = temperatureSensor.getTempCByIndex(0); // Get temperature from first sensor on bus
  
  // Check if sensor is detected
  if (temp == -127.00 || temp == 85.00) {
    // -127°C = sensor not detected (check wiring/pull-up resistor)
    // 85°C = sensor detected but not initialized properly
    return temp;  // Return error value for debugging
  }
  
  return temp;
}

// ============================================================================
// ULTRASONIC DISTANCE SENSOR FUNCTIONS
// ============================================================================

/**
 * Main function to read and validate distance from SEN0313 ultrasonic sensor
 * 
 * The SEN0313 sends 4-byte data packets via serial communication:
 * [Header][Distance_H][Distance_L][Checksum]
 * This function uses the original working logic from your standalone code.
 * 
 * @return bool - true if valid distance was successfully read, false otherwise
 */
bool readUltrasonicDistance() {
  // Clear any old data
  while (ultrasonicSerial.available()) {
    ultrasonicSerial.read();
  }
  
  // Wait for data to be available (with timeout to prevent blocking)
  unsigned long startTime = millis();
  while (ultrasonicSerial.available() < 4) {
    if (millis() - startTime > 1000) {  // 1 second timeout
      Serial.print(" [US timeout] ");  // Debug message
      return false;  // No data available
    }
  }
  
  // Use the original working logic - read with do-while loop
  do {
    for (int i = 0; i < 4; i++) {
      ultrasonicData[i] = ultrasonicSerial.read();
    }
  } while (ultrasonicSerial.read() == 0xff);
  ultrasonicSerial.flush();
  
  // Debug: Show raw bytes received
  Serial.print(" [Raw: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(ultrasonicData[i], HEX);
    Serial.print(" ");
  }
  Serial.print("] ");
  
  // Validate and process the data
  return validateAndProcessDistance();
}

// This function is no longer needed since we moved the logic back to readUltrasonicDistance()
// Keeping it commented for reference
/*
bool readUltrasonicPacket() {
  // This functionality is now handled directly in readUltrasonicDistance()
  // using the original working do-while loop approach
  return true;
}
*/

/**
 * Validate packet integrity and calculate distance measurement
 * 
 * This function uses the exact same validation logic from your original working code
 * to ensure distance readings work properly.
 * 
 * @return bool - true if data is valid and distance was successfully calculated
 */
bool validateAndProcessDistance() {
  // Check header byte (same as original)
  if (ultrasonicData[0] == 0xff) {
    // Calculate checksum (same as original)
    int sum;
    sum = (ultrasonicData[0] + ultrasonicData[1] + ultrasonicData[2]) & 0x00FF;
    
    // Verify checksum (same as original)
    if (sum == ultrasonicData[3]) {
      // Calculate distance (same as original)
      distanceCm = (ultrasonicData[1] << 8) + ultrasonicData[2];
      
      // Check minimum threshold (same as original)
      if (distanceCm > 0.01) {
        distanceCm = distanceCm / 10.0;  // Convert to cm
        return true;  // Valid reading
      }
    }
  }
  
  return false;  // Invalid reading
}

// ============================================================================
// WATER DETECTION SENSOR FUNCTIONS
// ============================================================================

/**
 * Read Grove water detection sensor from analog pin A0
 * 
 * The Grove water sensor works by measuring conductivity between two probes.
 * When water bridges the probes, resistance decreases, resulting in lower analog readings.
 * 
 * Typical readings:
 * - Dry condition: 800-1023 (high resistance, high voltage)
 * - Water present: 0-300 (low resistance, low voltage)
 */
void readWaterSensor() {
  waterSensorValue = analogRead(WATER_SENSOR_PIN);      // Read analog value (0-1023)
  waterDetected = (waterSensorValue < WATER_THRESHOLD); // Lower values indicate water presence
}

// ============================================================================
// WATER FLOW RATE SENSOR FUNCTIONS
// ============================================================================

/**
 * Interrupt Service Routine (ISR) for flow sensor pulse counting
 * 
 * This function is called automatically each time the flow sensor generates a pulse.
 * It runs in interrupt context, so it must be fast and avoid complex operations.
 * The 'volatile' keyword ensures the variable is properly handled in interrupt context.
 */
void flowPulseCounter() {
  flowPulseCount++;  // Increment pulse counter (each pulse = small volume of water)
}

/**
 * Calculate flow rate based on accumulated pulse count and elapsed time
 * 
 * Flow sensors generate pulses proportional to water flow. By counting pulses
 * over a known time period, we can calculate the flow rate in liters per minute.
 * 
 * Formula: Flow Rate = (Pulses/Second) × 60 ÷ Calibration Factor
 */
void calculateFlowRate() {
  unsigned long currentTime = millis();
  
  // Update flow rate calculation every 1000ms (1 second)
  if (currentTime - previousTime >= 1000) {
    // Temporarily disable interrupts to safely read/reset pulse count
    detachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN));
    
    // Calculate flow rate in liters per minute
    // Formula: (pulses/timespan) × (60 seconds/minute) ÷ (pulses per liter)
    flowRate = ((1000.0 / (currentTime - previousTime)) * flowPulseCount) / FLOW_CALIBRATION_FACTOR;
    
    // Reset counters for next measurement period
    flowPulseCount = 0;           // Clear pulse counter
    previousTime = currentTime;   // Update timestamp
    
    // Re-enable interrupt for continued pulse counting
    attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), flowPulseCounter, FALLING);
  }
}

// ============================================================================
// DATA OUTPUT AND DISPLAY FUNCTIONS
// ============================================================================

/**
 * Display all sensor readings in a formatted output to serial monitor
 * 
 * Output format: Temperature: XX.XX°C | Distance: XX.X cm | Water: X | Flow: XX.XX L/min
 * 
 * This function provides a comprehensive view of all system measurements
 * in a single line for easy monitoring and data logging.
 * 
 * @param temp - Temperature reading in Celsius
 * @param hasValidDistance - Flag indicating if ultrasonic reading is valid
 */
void displayReadings(float temp, bool hasValidDistance) {
  // Display temperature with 2 decimal places
  Serial.print(F("Temperature: "));
  Serial.print(temp, 2);
  Serial.print(F("°C"));
  
  // Display distance reading or error message
  if (hasValidDistance) {
    Serial.print(F(" | Distance: "));
    Serial.print(distanceCm, 1);          // 1 decimal place for distance
    Serial.print(F(" cm"));
  } else {
    Serial.print(F(" | Distance: No valid reading"));  // Sensor error or out of range
  }
  
  // Display water detection status (1 = water detected, 0 = dry)
  Serial.print(F(" | Water: "));
  Serial.print(waterDetected ? 1 : 0);
  
  // Display flow rate with 2 decimal places
  Serial.print(F(" | Flow: "));
  Serial.print(flowRate, 2);
  Serial.println(F(" L/min"));
}

// ============================================================================
// GSM MODULE & HTTP POST FUNCTIONS
// ============================================================================

/**
 * Helper function to trim leading spaces from string
 * Ensures clean JSON values without extra whitespace
 */
void trimLeadingSpaces(char* str) {
  char* start = str;
  // Find first non-space character
  while (*start == ' ') {
    start++;
  }
  // Shift string left to remove leading spaces
  if (start != str) {
    char* dest = str;
    while (*start) {
      *dest++ = *start++;
    }
    *dest = '\0';
  }
}

/**
 * Initialize GSM module at 9600 baud
 */
void initializeGSM() {
  delay(1000);
  
  Serial.println(F("GSM module initialized at 9600 baud"));
  sendCommand("AT");
  sendCommand("AT+CPIN?");
  sendCommand("AT+CSQ");
  
  // Enable automatic time sync from network
  Serial.println(F("Setting up network time sync..."));
  sendCommand("AT+CLTS=1");  // Enable local timestamp (gets time from network)
  delay(500);
  sendCommand("AT&W");       // Save settings
  delay(500);
  
  // Restart module to apply time sync
  Serial.println(F("Restarting to sync time..."));
  sendCommand("AT+CFUN=1,1");  // Restart GSM module
  delay(5000);  // Wait for restart
  
  sendCommand("AT");  // Check if module is back online
}

/**
 * Helper function to send AT command and wait for response
 */
void sendCommand(const char* command) {
  Serial.print(F(">> "));
  Serial.println(command);
  
  gsmSerial.println(command);
  delay(300);
  ShowSerialData();
}

/**
 * Helper function to read and display GSM serial data
 * Uses same timeout logic as working test file
 */
void ShowSerialData() {
  unsigned long startTime = millis();
  bool gotData = false;
  
  while (millis() - startTime < 1500) {
    if (gsmSerial.available()) {
      char c = gsmSerial.read();
      Serial.write(c);
      gotData = true;
    }
    if (gotData && !gsmSerial.available()) {
      delay(50);
      if (!gsmSerial.available()) break;
    }
  }
  
  if (!gotData) {
    Serial.println(F("(no response)"));
  }
  Serial.println();
}

/**
 * Get current date/time from GSM module's clock
 * Populates the global timestamp buffer
 */
void getTimestamp() {
  // Clear timestamp buffer
  timestamp[0] = '\0';
  
  // Request clock from GSM module (no question mark!)
  gsmSerial.println("AT+CCLK?");
  delay(500);
  
  // Read response and extract timestamp
  unsigned long startTime = millis();
  char response[100];
  int idx = 0;
  
  while (millis() - startTime < 1500 && idx < 99) {
    if (gsmSerial.available()) {
      char c = gsmSerial.read();
      response[idx++] = c;
      Serial.write(c);  // Debug: show what we receive
    }
  }
  response[idx] = '\0';
  
  // Parse timestamp from response: +CCLK: "YY/MM/DD,HH:MM:SS+TZ"
  char* timeStart = strstr(response, "\"");
  if (timeStart != NULL) {
    timeStart++; // Skip opening quote
    char* timeEnd = strstr(timeStart, "\"");
    if (timeEnd != NULL) {
      int len = timeEnd - timeStart;
      if (len > 0 && len < 24) {
        strncpy(timestamp, timeStart, len);
        timestamp[len] = '\0';
        
        Serial.print(F("\n[Timestamp extracted: "));
        Serial.print(timestamp);
        Serial.println(F("]"));
        return;
      }
    }
  }
  
  // If parsing failed, use fallback
  strcpy(timestamp, "no_network_time");
  Serial.println(F("\n[Warning: Could not get network time]"));
}

/**
 * Check if it's time to send HTTP POST and send sensor data
 * 
 * @param temperature - Current temperature reading
 * @param hasValidDistance - Whether distance reading is valid
 */
void checkAndSendHTTP(float temperature, bool hasValidDistance) {
  unsigned long currentMillis = millis();
  unsigned long timeSinceLastHTTP = currentMillis - lastHTTPTime;
  
  // Send HTTP POST every 30 seconds
  if (timeSinceLastHTTP >= HTTP_INTERVAL) {
    Serial.print(F("\n*** TIME TO SEND HTTP POST (Last sent "));
    Serial.print(timeSinceLastHTTP / 1000);
    Serial.println(F(" seconds ago) ***"));
    
    // Switch to GSM serial
    gsmSerial.listen();
    delay(100);  // Give time for serial switch
    
    // Send HTTP POST with sensor data
    sendHTTPPost(temperature, hasValidDistance);
    
    // Update timer AFTER sending completes
    lastHTTPTime = millis();
  }
}

/**
 * Send HTTP POST request with sensor data as JSON in request body
 * 
 * @param temperature - Current temperature reading
 * @param hasValidDistance - Whether distance reading is valid
 */
void sendHTTPPost(float temperature, bool hasValidDistance) {
  Serial.println(F("\n========== POST REQUEST =========="));
  
  // Step 1: Get current timestamp from GSM module
  getTimestamp();
  
  // Step 2: Check network registration
  Serial.println(F("[Checking network...]"));
  sendCommand("AT+CREG?");
  delay(200);  // Reduced from 500ms
  
  // Step 3: Shutdown any existing connections
  sendCommand("AT+CIPSHUT");
  delay(500);  // Reduced from 1000ms
  
  // Try to close bearer (ignore errors if not open)
  gsmSerial.println("AT+SAPBR=0,1");
  delay(1000);  // Reduced from 2000ms
  while (gsmSerial.available()) gsmSerial.read(); // Clear buffer
  
  // Step 4: Set connection type to GPRS
  sendCommand("AT+SAPBR=3,1,\"Contype\",\"GPRS\"");
  delay(300);  // Reduced from 500ms
  
  // Step 5: Set APN using buffer (EXACTLY like test file)
  char apnCmd[60];
  strcpy(apnCmd, "AT+SAPBR=3,1,\"APN\",\"");
  strcat(apnCmd, apn);
  strcat(apnCmd, "\"");
  sendCommand(apnCmd);
  delay(300);  // Reduced from 500ms
  
  // Step 6: Open GPRS bearer
  Serial.println(F("[Opening GPRS...]"));
  sendCommand("AT+SAPBR=1,1");
  delay(8000);  // Keep this - GPRS connection needs time
  
  // Step 7: Query bearer status
  sendCommand("AT+SAPBR=2,1");
  delay(500);  // Reduced from 1000ms
  
  // Step 8: Initialize HTTP service
  sendCommand("AT+HTTPINIT");
  delay(500);  // Reduced from 1000ms
  
  // Step 9: Set HTTP parameters - CID
  sendCommand("AT+HTTPPARA=\"CID\",1");
  delay(300);  // Reduced from 500ms
  
  // Step 10: Set URL (no parameters - data goes in body)
  // NOTE: SoftwareSerial has severe buffer limitations, send character-by-character
  Serial.println(F("[Setting URL char-by-char...]"));
  
  // Build complete command in debug console
  Serial.print(F("Full command: AT+HTTPPARA=\"URL\",\""));
  Serial.print(url);
  Serial.println(F("\""));
  
  // Send command prefix
  const char* cmdPrefix = "AT+HTTPPARA=\"URL\",\"";
  for (int i = 0; cmdPrefix[i] != '\0'; i++) {
    gsmSerial.write(cmdPrefix[i]);
    delay(10);  // 10ms per character
  }
  
  // Send URL character by character with delays
  for (int i = 0; url[i] != '\0'; i++) {
    gsmSerial.write(url[i]);
    delay(10);  // 10ms per character to avoid buffer overflow
    
    // Extra delay every 20 characters to let GSM process
    if ((i + 1) % 20 == 0) {
      delay(50);
    }
  }
  
  // Send closing quote
  gsmSerial.write('\"');
  delay(10);
  
  // Send newline
  gsmSerial.write('\r');
  gsmSerial.write('\n');
  delay(1000);  // Wait for GSM to process complete command
  ShowSerialData();
  
  // Step 11: Set content type to JSON
  sendCommand("AT+HTTPPARA=\"CONTENT\",\"application/json\"");
  delay(300);  // Reduced from 500ms
  
  // Step 12: Build JSON body with timestamp
  char jsonBody[200];  // Increased size for timestamp
  strcpy(jsonBody, "{\"timestamp\":\"");
  strcat(jsonBody, timestamp);
  strcat(jsonBody, "\",\"temperature\":");
  
  // Add temperature value
  char tempStr[10];
  dtostrf(temperature, 5, 2, tempStr);
  trimLeadingSpaces(tempStr);
  strcat(jsonBody, tempStr);
  
  // Add distance field
  strcat(jsonBody, ",\"distance\":");
  if (hasValidDistance) {
    char distStr[10];
    dtostrf(distanceCm, 5, 1, distStr);
    trimLeadingSpaces(distStr);
    strcat(jsonBody, distStr);
  } else {
    strcat(jsonBody, "null");
  }
  
  // Add water detection field
  strcat(jsonBody, ",\"waterDetected\":");
  strcat(jsonBody, waterDetected ? "true" : "false");
  
  // Add flow rate field
  strcat(jsonBody, ",\"flowRate\":");
  char flowStr[10];
  dtostrf(flowRate, 5, 2, flowStr);
  trimLeadingSpaces(flowStr);
  strcat(jsonBody, flowStr);
  
  // Close JSON object
  strcat(jsonBody, "}");
  
  // Calculate JSON body length
  int bodyLength = strlen(jsonBody);
  
  Serial.print(F("[JSON Body: "));
  Serial.print(jsonBody);
  Serial.println(F("]"));
  
  // Step 13: Prepare to send data - specify length and timeout
  char dataCmd[30];
  strcpy(dataCmd, "AT+HTTPDATA=");
  char lenStr[6];
  itoa(bodyLength, lenStr, 10);
  strcat(dataCmd, lenStr);
  strcat(dataCmd, ",10000");  // 10 second timeout
  sendCommand(dataCmd);
  delay(300);  // Reduced from 500ms
  
  // Step 14: Send the JSON data
  Serial.println(F("[Sending JSON...]"));
  gsmSerial.println(jsonBody);
  delay(1500);  // Reduced from 2000ms
  ShowSerialData();
  
  // Step 15: Execute HTTP POST
  Serial.println(F("[Executing POST...]"));
  sendCommand("AT+HTTPACTION=1");  // 1 = POST (0 = GET, 2 = HEAD)
  delay(8000);  // Keep this - HTTP request needs time
  
  // Step 16: Read HTTP response
  sendCommand("AT+HTTPREAD");
  delay(500);  // Reduced from 1000ms
  
  // Step 17: Terminate HTTP service
  sendCommand("AT+HTTPTERM");
  delay(500);  // Reduced from 1000ms
  
  // Step 18: Close GPRS bearer
  sendCommand("AT+SAPBR=0,1");
  delay(500);  // Reduced from 1000ms
  
  Serial.println(F("=================================\n"));
}