#include <Bluepad32.h>

// --- 定義腳位 ---
// 1. 底座 TT 馬達 (L9110S)
const int Motor_L_IA = 26; const int Motor_L_IB = 27; 
const int Motor_R_IA = 32; const int Motor_R_IB = 33; 

// 2. 滑軌與升降大馬達 (L298N)
const int Slide_IN1 = 15;  const int Slide_IN2 = 14;  // 水平滑軌 (HN-35GBE)
const int Lift_IN3 = 18;   const int Lift_IN4 = 19;   // 剪刀升降 (HN-35GBJ)

// 3. 末端夾爪 (SG92R)
const int CLAW_PIN = 21;   

// PWM 通道
const int chClaw = 0;

ControllerPtr myController;

void onConnectedController(ControllerPtr ctl) { 
  if (!myController) {
    Serial.println("控制器已連線");
    myController = ctl; 
  }
}
void onDisconnectedController(ControllerPtr ctl) { 
  if (myController == ctl) myController = nullptr; 
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  // 1. 啟動藍牙
  BP32.setup(&onConnectedController, &onDisconnectedController);
  
  // 2. 初始化夾爪 PWM
  ledcSetup(chClaw, 50, 14);   
  ledcAttachPin(CLAW_PIN, chClaw);
  
  // 3. 初始化所有直流馬達腳位 (全部設為輸出)
  pinMode(Motor_L_IA, OUTPUT); pinMode(Motor_L_IB, OUTPUT);
  pinMode(Motor_R_IA, OUTPUT); pinMode(Motor_R_IB, OUTPUT);
  pinMode(Slide_IN1, OUTPUT);  pinMode(Slide_IN2, OUTPUT);
  pinMode(Lift_IN3, OUTPUT);   pinMode(Lift_IN4, OUTPUT);
  
  Serial.println("等待連線...");
}

void loop() {
  BP32.update();
  
  if (myController && myController->isConnected()) {
    // 讀取類比軸數值
    int ly = myController->axisY();
    int ry = myController->axisRY();
    int dpad = myController->dpad(); // 讀取十字鍵
    
    // 每 200ms 監控一次數值
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 200) {
      Serial.printf("搖桿狀態 -> LY: %d | RY: %d | D-pad: %d\n", ly, ry, dpad);
      lastDebug = millis();
    }

    // --- A. 底座馬達控制 (左搖桿 LY) ---
    if (ly < -400) { // 全速前進
      digitalWrite(Motor_L_IA, HIGH); digitalWrite(Motor_L_IB, LOW);
      digitalWrite(Motor_R_IA, HIGH); digitalWrite(Motor_R_IB, LOW);
    } 
    else if (ly > 400) { // 全速後退
      digitalWrite(Motor_L_IA, LOW); digitalWrite(Motor_L_IB, HIGH);
      digitalWrite(Motor_R_IA, LOW); digitalWrite(Motor_R_IB, HIGH);
    } 
    else { // 停止
      digitalWrite(Motor_L_IA, LOW); digitalWrite(Motor_L_IB, LOW);
      digitalWrite(Motor_R_IA, LOW); digitalWrite(Motor_R_IB, LOW);
    }

    // --- B. 水平滑軌控制 (右搖桿 RY) ---
    if (ry < -400) { // 伸長
      digitalWrite(Slide_IN1, HIGH); digitalWrite(Slide_IN2, LOW);
    } 
    else if (ry > 400) { // 縮回
      digitalWrite(Slide_IN1, LOW);  digitalWrite(Slide_IN2, HIGH);
    } 
    else { // 停止 (自然斷電)
      digitalWrite(Slide_IN1, LOW);  digitalWrite(Slide_IN2, LOW);
    }

    // --- C. 剪刀升降控制 (十字鍵 D-pad) ---
    // Bluepad32 定義: 0x01 為上, 0x02 為下
    if (dpad & 0x01) { // 向上
      digitalWrite(Lift_IN3, HIGH); digitalWrite(Lift_IN4, LOW);
    } 
    else if (dpad & 0x02) { // 向下
      digitalWrite(Lift_IN3, LOW);  digitalWrite(Lift_IN4, HIGH);
    } 
    else { 
      // 停止 (使用 HIGH, HIGH 觸發 L298N 電子煞車，抵抗重力下滑)
      digitalWrite(Lift_IN3, HIGH); digitalWrite(Lift_IN4, HIGH);
    }

    // --- D. 夾爪控制 (X/O 鍵) ---
    static int clawAngle = 90;
    if (myController->a()) clawAngle = 180; // 按下 X (a) 張開
    if (myController->b()) clawAngle = 0;   // 按下 O (b) 夾緊
    ledcWrite(chClaw, map(clawAngle, 0, 180, 410, 2048));

  }
}