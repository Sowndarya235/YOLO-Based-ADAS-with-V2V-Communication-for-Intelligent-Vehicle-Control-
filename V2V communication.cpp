#include <WiFi.h>

// =====================================================
// ESP8266 WI-FI DETAILS
// =====================================================

const char* WIFI_SSID = "SensorFusion_Rover";
const char* WIFI_PASSWORD = "rover123";

IPAddress ESP8266_IP(192, 168, 4, 1);

const uint16_t TCP_PORT = 5000;

WiFiClient client;


// =====================================================
// L298N MOTOR PINS
// =====================================================

// LEFT MOTOR
#define ENA 25
#define IN1 26
#define IN2 27

// RIGHT MOTOR
#define ENB 14
#define IN3 32
#define IN4 33


// =====================================================
// MOTOR SPEEDS
// =====================================================

const int SPEED_NORMAL = 180;
const int SPEED_FAR = 200;
const int SPEED_MEDIUM = 130;
const int SPEED_CLOSE = 80;


// =====================================================
// STOP MOTORS
// =====================================================

void stopMotors()
{
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  Serial.println("MOTORS STOPPED");
}


// =====================================================
// MOVE FORWARD
// =====================================================

void moveForward(int speedValue)
{
  // Left motor forward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  // Right motor forward
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, speedValue);
  analogWrite(ENB, speedValue);

  Serial.print("FORWARD - SPEED: ");
  Serial.println(speedValue);
}


// =====================================================
// MOVE BACKWARD
// =====================================================

void moveBackward(int speedValue)
{
  // Left motor backward
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  // Right motor backward
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, speedValue);
  analogWrite(ENB, speedValue);

  Serial.print("BACKWARD - SPEED: ");
  Serial.println(speedValue);
}


// =====================================================
// PROCESS COMMAND
// =====================================================

void processCommand(String command)
{
  command.trim();

  Serial.print("Received: [");
  Serial.print(command);
  Serial.println("]");


  // ---------------------------------------------------
  // IGNORE ESP8266 CONNECTION MESSAGE
  // ---------------------------------------------------

  if (command == "CONNECTED_ESP8266")
  {
    Serial.println("ESP8266 connection message ignored");
    return;
  }


  // ---------------------------------------------------
  // NORMAL
  // ---------------------------------------------------

  if (command == "NORMAL")
  {
    moveForward(SPEED_NORMAL);
  }


  // ---------------------------------------------------
  // VEHICLE FAR
  // ---------------------------------------------------

  else if (command == "VEHICLE_FAR")
  {
    moveForward(SPEED_FAR);
  }


  // ---------------------------------------------------
  // VEHICLE MEDIUM
  // ---------------------------------------------------

  else if (command == "VEHICLE_MEDIUM")
  {
    moveForward(SPEED_MEDIUM);
  }


  // ---------------------------------------------------
  // VEHICLE CLOSE
  // ---------------------------------------------------

  else if (command == "VEHICLE_CLOSE")
  {
    moveForward(SPEED_CLOSE);
  }


  // ---------------------------------------------------
  // VEHICLE STOP
  // ---------------------------------------------------

  else if (command == "VEHICLE_STOP")
  {
    stopMotors();
  }


  // ---------------------------------------------------
  // NORMAL STOP
  // ---------------------------------------------------

  else if (command == "STOP")
  {
    stopMotors();
  }


  // ---------------------------------------------------
  // BACKWARD
  // ---------------------------------------------------

  else if (command == "BACKWARD")
  {
    moveBackward(SPEED_NORMAL);
  }


  // ---------------------------------------------------
  // UNKNOWN MESSAGE
  // ---------------------------------------------------

  else
  {
    Serial.println("IGNORED: Unknown message");
  }
}


// =====================================================
// CONNECT TO ESP8266 TCP SERVER
// =====================================================

bool connectToESP8266()
{
  Serial.println();
  Serial.println("Connecting to ESP8266 TCP server...");

  if (client.connect(ESP8266_IP, TCP_PORT))
  {
    Serial.println("ESP32 connected to ESP8266!");

    // Tell ESP8266 that ESP32 is ready
    client.println("ESP32_READY");

    return true;
  }

  Serial.println("TCP connection failed");

  return false;
}


// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("       ESP32 STARTING");
  Serial.println("================================");


  // ===================================================
  // MOTOR PIN SETUP
  // ===================================================

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);


  // ===================================================
  // SAFETY
  // ===================================================

  stopMotors();


  // ===================================================
  // CONNECT TO ESP8266 WI-FI
  // ===================================================

  WiFi.mode(WIFI_STA);

  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);


  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }


  Serial.println();
  Serial.println("Wi-Fi connected!");

  Serial.print("ESP32 IP address: ");
  Serial.println(WiFi.localIP());


  // ===================================================
  // CONNECT TO ESP8266 TCP SERVER
  // ===================================================

  while (!connectToESP8266())
  {
    delay(1000);
  }


  Serial.println();
  Serial.println("================================");
  Serial.println("          SYSTEM READY");
  Serial.println("================================");
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
  // ===================================================
  // CHECK WI-FI CONNECTION
  // ===================================================

  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Wi-Fi disconnected!");

    stopMotors();

    WiFi.disconnect();

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    delay(1000);

    return;
  }


  // ===================================================
  // CHECK TCP CONNECTION
  // ===================================================

  if (!client.connected())
  {
    Serial.println("ESP8266 TCP connection lost!");

    stopMotors();

    client.stop();

    delay(500);

    connectToESP8266();

    delay(100);

    return;
  }


  // ===================================================
  // RECEIVE DATA FROM ESP8266
  // ===================================================

  if (client.available())
  {
    String command = client.readStringUntil('\n');

    command.trim();


    if (command.length() > 0)
    {
      processCommand(command);


      // ------------------------------------------------
      // SEND ACKNOWLEDGEMENT
      // ------------------------------------------------

      if (command == "NORMAL" ||
          command == "VEHICLE_FAR" ||
          command == "VEHICLE_MEDIUM" ||
          command == "VEHICLE_CLOSE" ||
          command == "VEHICLE_STOP" ||
          command == "STOP" ||
          command == "BACKWARD")
      {
        client.print("EXECUTED: ");
        client.println(command);
      }
    }
  }


  delay(5);
}