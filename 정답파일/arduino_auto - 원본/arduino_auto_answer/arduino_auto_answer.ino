#include <mcp_can.h>
#include <mcp_can_dfs.h>
#include <SPI.h>

#define CAN_CS_PIN 10
#define CAN_ID_MOTOR_COMMAND  0x11
#define CAN_ID_SENSOR_DATA   0x12
#define CAN_ID_MOTOR_STATUS  0x13

const int TRIG_PIN = 22;
const int ECHO_PIN = 23;
const int motorIN1 = 2;
const int motorIN2 = 3;

////////////// Edit only here //////////////
const uint16_t MIN_DISTANCE = 3;    // 최소 거리
const uint16_t MAX_DISTANCE = 150;  // 최대 거리
const uint8_t MIN_SPEED = 0;        // 최소 속도
const uint8_t MAX_SPEED = 255;      // 최대 속도
////////////////////////////////////////////

uint8_t canData[8] = {0};
uint8_t receivedData[8];

uint8_t currentDirection = 0; 
uint8_t currentSpeed = 255;      
bool motorRunning = false;
bool autoMode = true;     

MCP_CAN CAN(CAN_CS_PIN);

void setup() {
    Serial.begin(9600);
    
    while(CAN.begin(MCP_ANY, CAN_500KBPS, MCP_16MHZ) != CAN_OK) {
        delay(100);
    }
    
    CAN.setMode(MCP_NORMAL);

    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(motorIN1, OUTPUT);
    pinMode(motorIN2, OUTPUT);
    
    Serial.println("Linear distance-based motor control initialized");
    Serial.println("Speed control: <5cm=0, >=150cm=255");
}

void loop() {
    uint16_t distance = readUltrasonicDistance();
    
    if (autoMode) {
        autoSpeedControl(distance);
    }
    
    sendSensorData();
    sendMotorStatus();

    if (CAN.checkReceive() == CAN_MSGAVAIL) {
        unsigned long canId;
        byte len;
        
        CAN.readMsgBuf(&canId, &len, receivedData);
        
        if (canId == CAN_ID_MOTOR_COMMAND) {
            if (len >= 3) {
                autoMode = (receivedData[2] == 1);
            }
            
            if (!autoMode) {
                motor_control(receivedData[0], receivedData[1]);
            }
        }
    }
    
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.print(" cm, Speed: ");
    Serial.print(currentSpeed);
    Serial.print(", Mode: ");
    Serial.println(autoMode ? "Auto" : "Manual");
    
    delay(100);
}

uint16_t readUltrasonicDistance() {
   digitalWrite(TRIG_PIN, LOW);
   delayMicroseconds(2);
   digitalWrite(TRIG_PIN, HIGH);
   delayMicroseconds(10);
   digitalWrite(TRIG_PIN, LOW);
   
   uint16_t duration = pulseIn(ECHO_PIN, HIGH);
   uint16_t distance = duration * 0.034 / 2;
   
   return distance;
}

////////////// Edit only here //////////////
void autoSpeedControl(uint16_t distance) {
    uint8_t targetSpeed = 0;
    
    // 거리에 따른 선형 속도 제어
    if (distance < MIN_DISTANCE) {
        targetSpeed = MIN_SPEED;
        Serial.print("Distance < 5cm, Speed: 0");
    } 
    else if (distance >= MAX_DISTANCE) {
        targetSpeed = MAX_SPEED;
        Serial.print("Distance >= 130cm, Speed: 255");
    } 
    else {
        // 5cm ~ 130cm 사이: 선형 보간
        // 공식: speed = (distance - MIN_DISTANCE) * (MAX_SPEED - MIN_SPEED) / (MAX_DISTANCE - MIN_DISTANCE) + MIN_SPEED
        targetSpeed = map(distance, MIN_DISTANCE, MAX_DISTANCE, MIN_SPEED, MAX_SPEED);
        Serial.print("Distance: ");
        Serial.print(distance);
        Serial.print("cm, Calculated Speed: ");
        Serial.print(targetSpeed);
    }
    
    Serial.println();
    motor_control(0, targetSpeed);
}
////////////////////////////////////////////

void sendSensorData() {
    uint16_t distance = readUltrasonicDistance();
    canData[0] = distance & 0xFF;
    canData[1] = (distance >> 8) & 0xFF;
    canData[2] = autoMode ? 1 : 0;
    
    CAN.sendMsgBuf(CAN_ID_SENSOR_DATA, 0, 3, canData);
}

void sendMotorStatus() {
    canData[0] = currentDirection;
    canData[1] = currentSpeed;
    canData[2] = motorRunning ? 1 : 0;
    canData[3] = autoMode ? 1 : 0;

    CAN.sendMsgBuf(CAN_ID_MOTOR_STATUS, 0, 4, canData);
}

void motor_control(uint8_t direction, uint8_t speed) {
    currentDirection = direction;
    currentSpeed = speed;

    switch(direction) {
        case 0:
            analogWrite(motorIN1, speed);
            analogWrite(motorIN2, 0);
            motorRunning = (speed > 0);
            break;
        case 1:
            analogWrite(motorIN1, 0);
            analogWrite(motorIN2, speed);
            motorRunning = (speed > 0);
            break;
        default:
            analogWrite(motorIN1, 0);
            analogWrite(motorIN2, 0);
            motorRunning = false;
            currentSpeed = 0;
    }
}