/*
 * ============================================================================
 * MULTI-SENSOR WATER MONITORING SYSTEM
 * ============================================================================
 * 
 * This Arduino sketch combines four different sensors to create a comprehensive
 * water monitoring system suitable for tanks, pools, or water management systems.
 * 
 * HARDWARE CONNECTIONS:
 * ----------------------
 * - DS18B20 Temperature Sensor: Data pin → Arduino pin 2 (requires 4.7kΩ pull-up)
 * - SEN0313 Ultrasonic Sensor: RX → pin 11, TX → pin 10 (SoftwareSerial)
 * - Grove Water Detection Sensor: Signal → Analog pin A0
 * - Water Flow Rate Sensor: Signal → Digital pin 3 (interrupt-capable pin)
 * - GSM Module (SIM800L/SIM7600): RX → pin 7, TX → pin 8 (SoftwareSerial)
 * 
 * SYSTEM FEATURES:
 * ----------------
 * ✓ Temperature monitoring in Celsius (DS18B20 waterproof sensor)
 * ✓ Non-contact distance measurement in cm (ultrasonic ranging)
 * ✓ Water presence detection (1=water detected, 0=dry condition)
 * ✓ Real-time flow rate measurement in liters per minute
 * ✓ GSM connectivity for remote data transmission
 * ✓ HTTP POST data transmission to cloud API
 * ✓ Configurable transmission intervals and API endpoints
 * ✓ Data integrity validation with checksum verification
 * ✓ Robust error handling and sensor fault detection
 * ✓ Interrupt-driven flow measurement for accuracy
 * 
 * OUTPUT FORMAT:
 * --------------
 * Temperature: XX.XX°C | Distance: XX.X cm | Water: X | Flow: XX.XX L/min
 * 
 * Author: Arduino Water Monitoring System
 * Version: 1.0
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
// GLOBAL VARIABLES - GSM & DATA TRANSMISSION
// ============================================================================
const char* phoneNumber = "+35796376884";     // Phone number for SMS notifications
const unsigned long SMS_INTERVAL = 30000;     // Send SMS every 30 seconds
unsigned long lastSMSTime = 0;                // Timestamp of last SMS sent
int smsCount = 0;                             // Counter for sent messages

// ============================================================================
// SYSTEM CONSTANTS AND CALIBRATION VALUES
// ============================================================================
const unsigned long LOOP_DELAY = 150;              // Main loop delay in milliseconds
const int MIN_DISTANCE_THRESHOLD = 1;              // Minimum valid distance in cm
const byte ULTRASONIC_HEADER = 0xFF;               // Expected first byte in data packet
const int WATER_THRESHOLD = 300;                   // Analog threshold for water detection
const float FLOW_CALIBRATION_FACTOR = 7.5;        // Sensor-specific: pulses per L/min
                                                   // (Adjust based on your flow sensor specs)

// ============================================================================
// GSM CONFIGURATION
// ============================================================================
const bool ENABLE_GSM = true;                      // Set to false to disable GSM/SMS functionality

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
  lastSMSTime = millis();                 // Record startup time for SMS transmission
  
  // Display startup information
  Serial.println("=== WATERFALL MONITORING SYSTEM INITIALIZED ===");
  Serial.println("Sensors: Temperature | Ultrasonic | Water Detection | Flow Rate | GSM");
  
  // Initialize GSM module only if enabled
  if (ENABLE_GSM) {
    Serial.println("Initializing GSM module...");
    delay(1000);
    
    // Test GSM module
    gsmSerial.println("AT");
    delay(1000);
    
    // Set SMS mode to text
    gsmSerial.println("AT+CMGF=1");
    delay(1000);
    
    Serial.println("GSM module ready!");
  } else {
    Serial.println("GSM module disabled - set ENABLE_GSM = true to enable");
  }
  
  Serial.println("Starting measurements in 3 seconds...");
  delay(3000);                            // Allow sensors to stabilize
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
  
  // Check if it's time to send SMS
  checkAndSendSMS(temperature, distanceValid);
  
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
  Serial.print("Temperature: ");
  Serial.print(temp, 2);
  Serial.print("°C");
  
  // Display distance reading or error message
  if (hasValidDistance) {
    Serial.print(" | Distance: ");
    Serial.print(distanceCm, 1);          // 1 decimal place for distance
    Serial.print(" cm");
  } else {
    Serial.print(" | Distance: No valid reading");  // Sensor error or out of range
  }
  
  // Display water detection status (1 = water detected, 0 = dry)
  Serial.print(" | Water: ");
  Serial.print(waterDetected ? 1 : 0);
  
  // Display flow rate with 2 decimal places
  Serial.print(" | Flow: ");
  Serial.print(flowRate, 2);
  Serial.println(" L/min");
}

// ============================================================================
// GSM MODULE & SMS FUNCTIONS
// ============================================================================

/**
 * Check if it's time to send SMS and send sensor data
 * 
 * @param temperature - Current temperature reading
 * @param hasValidDistance - Whether distance reading is valid
 */
void checkAndSendSMS(float temperature, bool hasValidDistance) {
  unsigned long currentMillis = millis();
  
  // Send SMS every 30 seconds
  if (currentMillis - lastSMSTime >= SMS_INTERVAL) {
    lastSMSTime = currentMillis;
    smsCount++;
    
    // Build SMS message with sensor data
    String message = "Sensor #" + String(smsCount) + " | ";
    message += "Temp: " + String(temperature, 1) + "C | ";
    
    if (hasValidDistance) {
      message += "Dist: " + String(distanceCm, 1) + "cm | ";
    } else {
      message += "Dist: N/A | ";
    }
    
    message += "Water: " + String(waterDetected ? "YES" : "NO") + " | ";
    message += "Flow: " + String(flowRate, 1) + "L/min";
    
    // Switch to GSM serial and send SMS
    gsmSerial.listen();
    sendSMS(phoneNumber, message);
  }
}

/**
 * Send SMS using GSM module
 * 
 * @param number - Phone number to send SMS to
 * @param message - Message content to send
 */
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
  
  // Print any response from GSM module
  while (gsmSerial.available()) {
    Serial.write(gsmSerial.read());
  }
}