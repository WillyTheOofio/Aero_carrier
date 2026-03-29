#include <ps5Controller.h>
#include <ESP32Servo.h>
#include <WiFi.h> // 引入 WiFi 函式庫以利後續強制關閉

// --- 1. 腳位定義 (依照你的硬體接線) ---
// L9110S 馬達驅動板腳位
const int motorLeft_IA = 26;
const int motorLeft_IB = 27;
const int motorRight_IA = 32;
const int motorRight_IB = 33;

// 伺服馬達腳位
const int armServoPin = 18;

// --- 2. 物件與變數宣告 ---
Servo armServo;
float currentArmAngle = 90.0; // 手臂初始角度設在中間值

void setup() {
  Serial.begin(115200);

  // 【防干擾機制】強制關閉 ESP32 的 Wi-Fi 模組，將所有資源留給藍牙
  WiFi.mode(WIFI_OFF);
  
  // 初始化馬達腳位為輸出模式
  pinMode(motorLeft_IA, OUTPUT);
  pinMode(motorLeft_IB, OUTPUT);
  pinMode(motorRight_IA, OUTPUT);
  pinMode(motorRight_IB, OUTPUT);
  
  // 確保初始狀態馬達是停止的
  stopAllMotors();

  // 初始化伺服馬達
  armServo.attach(armServoPin);
  armServo.write(currentArmAngle);

  // 啟動 PS5 藍牙連線 (!!! 務必把下面這串換成你搖桿真正的 MAC 位址 !!!)
  ps5.begin("A1:B2:C3:D4:E5:F6"); 
  Serial.println("ESP32 已準備好，等待 PS5 連線...");
}

void loop() {
  // 檢查搖桿是否連線
  if (ps5.isConnected()) {
    
    // --- A. 底盤控制 (左搖桿 Arcade Drive 混控) ---
    int leftY = ps5.LStickY(); // 前後 (-127 到 127)
    int leftX = ps5.LStickX(); // 左右 (-127 到 127)

    // 設定死區 (Deadzone)，避免搖桿沒推時車子微微抖動
    if (abs(leftY) < 15) leftY = 0;
    if (abs(leftX) < 15) leftX = 0;

    // 將搖桿數值放大至 PWM 範圍 (-255 到 255)
    int drive = map(leftY, -127, 127, -255, 255);
    int turn = map(leftX, -127, 127, -255, 255);

    // 混控計算左右輪速度
    int leftSpeed = constrain(drive + turn, -255, 255);
    int rightSpeed = constrain(drive - turn, -255, 255);

    // 驅動馬達
    driveMotorL9110S(motorLeft_IA, motorLeft_IB, leftSpeed);
    driveMotorL9110S(motorRight_IA, motorRight_IB, rightSpeed);

    // --- B. 手臂伺服馬達控制 (右搖桿上下無段控制) ---
    int rightY = ps5.RStickY();
    
    if (abs(rightY) > 15) {
      // 數值 50.0 是靈敏度，數字越大手臂轉越慢
      float armSpeed = rightY / 50.0; 
      currentArmAngle += armSpeed;
      
      // 限制角度避免機構卡死 (0 到 180 度之間)
      currentArmAngle = constrain(currentArmAngle, 0, 180); 
      armServo.write(currentArmAngle);
    }
    
  } else {
    // 【斷線保護機制 Fail-Safe】如果藍牙斷線，立刻停止所有馬達
    stopAllMotors();
  }
  
  delay(20); // 稍微延遲讓控制迴圈穩定
}

// === L9110S 專用馬達驅動函式 ===
void driveMotorL9110S(int pinIA, int pinIB, int speed) {
  if (speed > 0) {
    // 正轉：IA 給 PWM 訊號，IB 設為 0 (LOW)
    analogWrite(pinIA, speed);
    analogWrite(pinIB, 0);
  } else if (speed < 0) {
    // 反轉：IA 設為 0 (LOW)，IB 給 PWM 訊號 (記得把 speed 轉回正數)
    analogWrite(pinIA, 0);
    analogWrite(pinIB, -speed);
  } else {
    // 停止：IA 和 IB 都設為 0
    analogWrite(pinIA, 0);
    analogWrite(pinIB, 0);
  }
}

// === 停止所有馬達函式 ===
void stopAllMotors() {
  analogWrite(motorLeft_IA, 0);
  analogWrite(motorLeft_IB, 0);
  analogWrite(motorRight_IA, 0);
  analogWrite(motorRight_IB, 0);
}