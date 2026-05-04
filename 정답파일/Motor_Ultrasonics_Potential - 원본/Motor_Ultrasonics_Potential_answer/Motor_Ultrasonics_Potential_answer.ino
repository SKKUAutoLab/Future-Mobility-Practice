#include <mcp_can.h>
#include <mcp_can_dfs.h>
#include <SPI.h>

#define CAN_CS_PIN 10
#define CAN_ID_MOTOR_COMMAND  0x11
#define CAN_ID_SENSOR_DATA   0x12
#define CAN_ID_MOTOR_STATUS  0x13

////////////// Edit only here //////////////
const int TRIG_PIN = 22;
const int ECHO_PIN = 23;
const int motorIN1 = 2;
const int motorIN2 = 3;
////////////////////////////////////////////

uint8_t canData[8] = {0};
uint8_t receivedData[8];

uint8_t currentDirection = 0; 
uint8_t currentSpeed = 255;      
bool motorRunning = false;    

MCP_CAN CAN(CAN_CS_PIN);

void setup() {

    Serial.begin(9600); // 시리얼 모니터 켜기
    Serial.println("Arduino Start!"); 

    // 여기서 멈추는지 확인
    while(CAN.begin(MCP_ANY, CAN_500KBPS, MCP_16MHZ) != CAN_OK) {
        Serial.println("CAN Init Failed..."); // 실패하면 이 메시지가 계속 뜸
        delay(1000);
    }
    
    Serial.println("CAN Init Success!"); // 성공하면 이 메시지가 뜸
    CAN.setMode(MCP_NORMAL);

    // while(CAN.begin(MCP_ANY, CAN_500KBPS, MCP_16MHZ) != CAN_OK) {
    //     delay(100);
    // }

    // CAN.setMode(MCP_NORMAL);

////////////// Edit only here //////////////
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(motorIN1, OUTPUT);
    pinMode(motorIN2, OUTPUT);
////////////////////////////////////////////
}

void loop() {
    sendSensorData();
    sendMotorStatus();

    if (CAN.checkReceive() == CAN_MSGAVAIL) {
        unsigned long canId;
        byte len;

        CAN.readMsgBuf(&canId, &len, receivedData);

        if (canId == CAN_ID_MOTOR_COMMAND) {
            motor_control(receivedData[0], receivedData[1]);
        }
    }

    delay(100);
}

uint16_t readUltrasonicDistance() {
   digitalWrite(TRIG_PIN, LOW);
   delayMicroseconds(2);
   digitalWrite(TRIG_PIN, HIGH);
   delayMicroseconds(10);
   digitalWrite(TRIG_PIN, LOW);

   //uint16_t duration = pulseIn(ECHO_PIN, HIGH);
   unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
   uint16_t distance = duration * 0.034 / 2;

   return distance;
}

void sendSensorData() {
    uint16_t distance = readUltrasonicDistance();
    canData[0] = distance & 0xFF;
    canData[1] = (distance >> 8) & 0xFF;

    CAN.sendMsgBuf(CAN_ID_SENSOR_DATA, 0, 2, canData);
}

void sendMotorStatus() {
    canData[0] = currentDirection;
    canData[1] = currentSpeed;
    canData[2] = motorRunning ? 1 : 0;
    canData[3] = 0;

    CAN.sendMsgBuf(CAN_ID_MOTOR_STATUS, 0, 4, canData);
}

void motor_control(uint8_t direction, uint8_t speed) {
    currentDirection = direction;
    currentSpeed = speed;

////////////// Edit only here //////////////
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
////////////////////////////////////////////

}