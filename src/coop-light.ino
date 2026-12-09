// 鸡舍灯 · ESP32 Coop Light Timer
// 原创：NTP 对时 + 光敏判断 + 手动 30 分钟 override + 断网降级
// 硬件：继电器 GPIO5（低电平吸合），光敏分压 GPIO34，按键 GPIO0，红灯 GPIO2
// 注意：继电器接市电/12V 灯时，务必装进封闭盒子，不要带电操作

#include <WiFi.h>
#include <time.h>

const char* WIFI_SSID = "your-wifi";
const char* WIFI_PASS = "your-password";

#define RELAY_PIN 5
#define LDR_PIN 34
#define BTN_PIN 0
#define LED_PIN 2

const int ON_HOUR = 17, ON_MIN = 30;   // 开灯 17:30
const int OFF_HOUR = 21, OFF_MIN = 0;  // 关灯 21:00
const int DARK_THRESHOLD = 1500;       // ADC 低于此值算天黑（光敏值越小越亮，按实际调）
const unsigned long MANUAL_MS = 30UL * 60UL * 1000UL;

bool lampOn = false;
bool manualUntil = false;
unsigned long manualEnd = 0;
bool wifiOk = false;
bool btnPressed = false;
unsigned long lastLogMs = 0;

static void setLamp(bool on, const char* reason) {
  if (on == lampOn) return;
  lampOn = on;
  digitalWrite(RELAY_PIN, on ? LOW : HIGH);  // 继电器低电平吸合
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  Serial.printf("灯 %s，原因：%s\n", on ? "开" : "关", reason);
}

static bool inWindow(struct tm& t) {
  int nowMin = t.tm_hour * 60 + t.tm_min;
  return nowMin >= ON_HOUR * 60 + ON_MIN && nowMin < OFF_HOUR * 60 + OFF_MIN;
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long s = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - s < 15000) delay(500);
  wifiOk = (WiFi.status() == WL_CONNECTED);
  if (wifiOk) configTime(8 * 3600, 0, "ntp.aliyun.com");
  Serial.println(wifiOk ? "WiFi 已连接" : "WiFi 失败，降级为开机计时");
}

void loop() {
  unsigned long now = millis();

  // 手动按键：按一次，强制开灯 30 分钟
  if (digitalRead(BTN_PIN) == LOW && !btnPressed) {
    btnPressed = true;
    manualEnd = now + MANUAL_MS;
    manualUntil = true;
    setLamp(true, "手动开灯 30 分钟");
  } else if (digitalRead(BTN_PIN) == HIGH) {
    btnPressed = false;
  }
  if (manualUntil && now > manualEnd) manualUntil = false;

  struct tm t;
  bool timeOk = wifiOk && getLocalTime(&t);
  int ldr = analogRead(LDR_PIN);
  bool dark = ldr > DARK_THRESHOLD;  // 分压接法：越暗 ADC 越大，按实际接线调阈值

  if (manualUntil) {
    setLamp(true, "手动模式");
  } else if (timeOk) {
    if (inWindow(t) && dark) setLamp(true, "在时间窗内且天黑");
    else setLamp(false, inWindow(t) ? "天还亮" : "不在时间窗内");
  } else {
    // 降级：开机后 2~6 小时开灯（约等于傍晚），其余时间关灯
    unsigned long upHours = now / 3600000UL;
    setLamp(upHours >= 2 && upHours < 6, "断网降级模式");
  }

  if (now - lastLogMs > 60000) {
    lastLogMs = now;
    Serial.printf("光敏 %d 天黑=%d 灯=%d\n", ldr, dark, lampOn);
  }
  delay(1000);
}
