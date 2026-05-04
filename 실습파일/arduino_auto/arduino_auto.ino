#include <mcp_can.h>
#include <mcp_can_dfs.h>
#include <SPI.h>

#define CAN_CS_PIN 10
#define CAN_ID_MOTOR_COMMAND  0x11
#define CAN_ID_SENSOR_DATA   0x12
#define CAN_ID_MOTOR_STATUS  0x13

////////////// Edit only here //////////////
const int TRIG_PIN = ;
const int ECHO_PIN = ;
const int motorIN1 = ;
const int motorIN2 = ;
////////////////////////////////////////////

////////////// Edit only here //////////////
const uint16_t MIN_DISTANCE = ;    // 최소 거리
const uint16_t MAX_DISTANCE = ;  // 최대 거리
const uint8_t MIN_SPEED = ;        // 최소 속도
const uint8_t MAX_SPEED = ;      // 최대 속도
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

////////////// Edit only here //////////////
    pinMode(TRIG_PIN, );
    pinMode(ECHO_PIN, );
    pinMode(motorIN1, );
    pinMode(motorIN2, );
////////////////////////////////////////////
    
    Serial.println("Linear distance-based motor control initialized");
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
        targetSpeed = ;
        Serial.print("Distance < cm, Speed: ");
    } 
    else if (distance >= MAX_DISTANCE) {
        targetSpeed = ;
        Serial.print("Distance >= cm, Speed: ");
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
    motor_control(    );
}
////////////////////////////////////////////

void sendSensorData() {
    uint16_t distance = readUltrasonicDistance();
    canData[0] = distance & 0xFF;
    canData[1] = (distance >> 8) & 0xFF;

    ////////////// Edit only here //////////////
    // TODO: autoMode 상태(자동=1, 수동=0)를 1바이트로 표현해서 넣기
    canData[2] = ;
    ////////////////////////////////////////////

    CAN.sendMsgBuf(CAN_ID_SENSOR_DATA, 0, 3, canData);
}

void sendMotorStatus() {
    canData[0] = currentDirection;
    canData[1] = currentSpeed;

    ////////////// Edit only here //////////////
    // TODO: 모터 동작 여부(motorRunning)를 1(ON)/0(OFF)으로 넣기
    canData[2] = ;
    // TODO: autoMode 상태(자동=1, 수동=0)를 넣기
    canData[3] = ;
    ////////////////////////////////////////////

    CAN.sendMsgBuf(CAN_ID_MOTOR_STATUS, 0, 4, canData);
}

void motor_control(uint8_t direction, uint8_t speed) {
    currentDirection = direction;
    currentSpeed = speed;
////////////// Edit only here //////////////
    switch(direction) {
        case 0:
            // TODO: 정방향 주행 시 모터 IN1에는 속도를, IN2는 0으로 출력하기
            break;
        case 1:
            // TODO: 역방향 주행 시 모터 IN1은 0, IN2에는 속도를 출력하기
            break;
        default:
            

    }
////////////////////////////////////////////

}