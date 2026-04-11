#include <Bluepad32.h>

// ==========================================
// ⚙️ 硬體腳位定義 (還原麵包板與 Aero Carrier 配置)
// ==========================================
// L9110S 左輪馬達
const int Motor_L_IA = 26; 
const int Motor_L_IB = 27; 
// L9110S 右輪馬達
const int Motor_R_IA = 32; 
const int Motor_R_IB = 33; 

// 伺服馬達腳位
const int SERVO_BIG_PIN = 13;   // 大馬達 (手臂升降)
const int SERVO_SMALL_PIN = 14; // 小馬達 (夾爪開合)

// --- 內建硬體 PWM 設定 (避開記憶體衝突) ---
const int servoBigChannel = 0;
const int servoSmallChannel = 1;

void writeServo(int channel, int angle) {
  // 將 0~180 度轉換為 14-bit PWM 訊號 (約 410~2048)
  int duty = map(angle, 0, 180, 410, 2048);
  ledcWrite(channel, duty);
}

ControllerPtr myController;

// 當搖桿連線時觸發
void onConnectedController(ControllerPtr ctl) {
  if (myController == nullptr) {
    Serial.println("連線成功！抓到搖桿了！");
    myController = ctl;
  }
}

// 當搖桿斷線時觸發
void onDisconnectedController(ControllerPtr ctl) {
  if (myController == ctl) {
    Serial.println("搖桿已斷線...");
    myController = nullptr;
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("系統啟動，等待搖桿配對...");

  // 1. 優先啟動 Bluepad32 (確保記憶體分配)
  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.forgetBluetoothKeys(); 

  // 2. 初始化 L9110S 馬達腳位
  pinMode(Motor_L_IA, OUTPUT);
  pinMode(Motor_L_IB, OUTPUT);
  pinMode(Motor_R_IA, OUTPUT);
  pinMode(Motor_R_IB, OUTPUT);

  // 3. 初始化伺服馬達 PWM 通道 (50Hz, 14-bit)
  ledcSetup(servoBigChannel, 50, 14); 
  ledcAttachPin(SERVO_BIG_PIN, servoBigChannel);
  
  ledcSetup(servoSmallChannel, 50, 14); 
  ledcAttachPin(SERVO_SMALL_PIN, servoSmallChannel);
}

void loop() {
  // 不斷更新藍牙狀態
  BP32.update();

  if (myController && myController->isConnected()) {
    if (myController->isGamepad()) {
      
      // 讀取數值 (範圍: -511 到 512)
      int leftY = myController->axisY();   // 左搖桿前後 (前負後正)
      int leftX = myController->axisX();   // 左搖桿左右
      int rightY = myController->axisRY(); // 右搖桿前後 (控制手臂)

      // ==========================================
      // 🦾 1. 機構控制 (雙伺服馬達)
      // ==========================================
      
      // 右搖桿控制大馬達 (手臂升降)
      int armAngle = map(rightY, -511, 512, 0, 180);
      writeServo(servoBigChannel, armAngle); 

      // 使用按鍵控制小馬達 (夾爪開合)
      static int clawAngle = 90; 
      if (myController->a()) clawAngle = 180; // 按下 叉叉(X) 打開
      if (myController->b()) clawAngle = 0;   // 按下 圈圈(O) 夾緊
      writeServo(servoSmallChannel, clawAngle);

      // ==========================================
      // 🚀 2. 動力控制 (L9110S 雙輪驅動)
      // ==========================================
      
      // 設定死區 (Deadzone) +/- 50 避免抖動
      if (leftY < -50) {
        // 前進
        int speed = map(leftY, -50, -511, 0, 255);
        analogWrite(Motor_L_IA, speed); analogWrite(Motor_L_IB, 0);    
        analogWrite(Motor_R_IA, speed); analogWrite(Motor_R_IB, 0);    
      } 
      else if (leftY > 50) {
        // 後退
        int speed = map(leftY, 50, 512, 0, 255);
        analogWrite(Motor_L_IA, 0); analogWrite(Motor_L_IB, speed);
        analogWrite(Motor_R_IA, 0); analogWrite(Motor_R_IB, speed);
      } 
      else if (leftX < -50) {
        // 左旋轉
        int speed = map(leftX, -50, -511, 0, 255);
        analogWrite(Motor_L_IA, 0); analogWrite(Motor_L_IB, speed); 
        analogWrite(Motor_R_IA, speed); analogWrite(Motor_R_IB, 0); 
      }
      else if (leftX > 50) {
        // 右旋轉
        int speed = map(leftX, 50, 512, 0, 255);
        analogWrite(Motor_L_IA, speed); analogWrite(Motor_L_IB, 0); 
        analogWrite(Motor_R_IA, 0); analogWrite(Motor_R_IB, speed); 
      }
      else {
        // 停止
        analogWrite(Motor_L_IA, 0); analogWrite(Motor_L_IB, 0);
        analogWrite(Motor_R_IA, 0); analogWrite(Motor_R_IB, 0);
      }
      
      // 序列埠監控輸出 (偵錯用)
      static unsigned long lastPrint = 0;
      if (millis() - lastPrint > 200) {
        Serial.printf("LY:%d | RY:%d | Claw:%d\n", leftY, rightY, clawAngle);
        lastPrint = millis();
      }
    }
  }
}