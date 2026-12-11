// BANG CHUYEN PHAN LOAI MAU TU DONG + DASHBOARD COREIOT
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ===== Dien thong tin ket noi =====
const char* WIFI_TEN = "YOUR WIFI NAME";
const char* WIFI_MK  = "YOUR WIFI PASSWORD";
const char* TOKEN    = "BangChuyen_PhanLoai";
const char* COREIOT_HOST = "app.coreiot.io";
const int   COREIOT_PORT = 1883;
// ==================================

const int MOTOR = 1;
const int SV_PIN[3]  = {14, 41, 42};   // servo 1 do, servo 2 xanh duong, servo 3 xanh la
const int SV_KENH[3] = {2, 3, 4};
const int IR_PIN[3]  = {21, 47, 38};
const int IR0 = 7;
const int S2 = 4, S3 = 5, OUT = 6;
const int BTN_START = 39, BTN_MODE = 40, BTN_RESET = 2;

// ===== Thong so chinh =====
int GOC_NGHI[3] = {0, 0, 0};
int GOC_GAT[3]  = {60, 60, 60};
int DUTY = 50;
int GIU_GAT_MS = 600;
int CHO_TRUOC_DUNG_MS = 0;
int ON_DINH_MS = 300;
float TROI = 1.05;
float TRUNG_TINH = 3.0;
// ==========================

const char* TEN[4] = {"KHONG XAC DINH", "DO", "XANH DUONG", "XANH LA"};

struct Hang { int v[16]; int dau = 0, cuoi = 0; };
Hang q[3];
int soLuong(Hang &h) { return (h.cuoi - h.dau + 16) % 16; }
void them(Hang &h, int x) { if (soLuong(h) < 15) { h.v[h.cuoi] = x; h.cuoi = (h.cuoi + 1) % 16; } }
int lay(Hang &h) { int x = h.v[h.dau]; h.dau = (h.dau + 1) % 16; return x; }

int dem[4] = {0, 0, 0, 0};
bool chay = false, tuDong = true;
bool irTruoc[3] = {false, false, false}, ir0Truoc = false;
unsigned long tGat[3] = {0, 0, 0}, tIR[3] = {0, 0, 0}, tIR0 = 0;

// Du lieu gui dashboard
int mauVuaDoc = -1;
float pR = 0, pG = 0, pB = 0;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long tKetNoi = 0, tGui = 0;
volatile int lenh = 0;     // lenh tu dashboard: 1 chay, 2 dung, 3 tu dong, 4 thu cong, 5 xoa dem

void servoWrite(int pin, int goc) {
  int us = map(goc, 0, 180, 500, 2400);
  ledcWrite(pin, (uint32_t)us * 16383 / 20000);
}

void motorRaw(bool bat) {
  if (bat) {
    for (int d = DUTY / 2; d < DUTY; d += 10) { ledcWrite(MOTOR, d); delay(15); }
    ledcWrite(MOTOR, DUTY);
  } else ledcWrite(MOTOR, 0);
}

// ---------- Gui du lieu len CoreIoT ----------
void guiTrangThai() {
  if (!mqtt.connected()) return;
  JsonDocument d;
  d["status"] = chay ? "CHAY" : "DUNG";
  d["running"] = chay;
  d["mode"] = tuDong ? "TU DONG" : "THU CONG";
  d["auto_mode"] = tuDong;
  d["count_red"] = dem[1];
  d["count_blue"] = dem[2];
  d["count_green"] = dem[3];
  d["count_unknown"] = dem[0];
  d["count_total"] = dem[0] + dem[1] + dem[2] + dem[3];
  if (mauVuaDoc >= 0) {
    d["last_color"] = TEN[mauVuaDoc];
    d["r_pct"] = pR; d["g_pct"] = pG; d["b_pct"] = pB;
  }
  d["rssi"] = WiFi.RSSI();
  char buf[400];
  serializeJson(d, buf);
  mqtt.publish("v1/devices/me/telemetry", buf);
}

void motor(bool bat) {
  motorRaw(bat); chay = bat;
  Serial.println(bat ? ">> Bang chuyen: CHAY" : ">> Bang chuyen: DUNG");
  guiTrangThai();
}

void datCheDo(bool tuDongMoi) {
  tuDong = tuDongMoi;
  Serial.println(tuDong ? ">> Che do: TU DONG" : ">> Che do: THU CONG (chi chay bang chuyen)");
  guiTrangThai();
}

void xoaDem() {
  for (int i = 0; i < 4; i++) dem[i] = 0;
  for (int i = 0; i < 3; i++) q[i].dau = q[i].cuoi = 0;
  Serial.println(">> Da xoa dem va hang doi");
  guiTrangThai();
}

// Nhan lenh tu dashboard (RPC)
void nhanLenh(char* topic, byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  String method = d["method"] | "";
  String t = topic;
  String id = t.substring(t.lastIndexOf('/') + 1);
  String traLoi = "{}";
  if (method == "setValue")        { bool v = d["params"]; lenh = v ? 1 : 2; traLoi = v ? "true" : "false"; }
  else if (method == "getValue")   { traLoi = chay ? "true" : "false"; }
  else if (method == "setMode")    { bool v = d["params"]; lenh = v ? 3 : 4; traLoi = v ? "true" : "false"; }
  else if (method == "getMode")    { traLoi = tuDong ? "true" : "false"; }
  else if (method == "resetCount") { lenh = 5; }
  mqtt.publish(("v1/devices/me/rpc/response/" + id).c_str(), traLoi.c_str());
}

void giuKetNoi() {
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - tKetNoi > 10000) {
      tKetNoi = millis();
      Serial.println("... dang ket noi Wi-Fi");
      WiFi.disconnect(); WiFi.begin(WIFI_TEN, WIFI_MK);
    }
    return;
  }
  if (!mqtt.connected()) {
    if (millis() - tKetNoi > 5000) {
      tKetNoi = millis();
      Serial.print("... dang ket noi CoreIoT: ");
      if (mqtt.connect("BangChuyen_PhanLoai", TOKEN, NULL)) {
        Serial.println("THANH CONG");
        mqtt.subscribe("v1/devices/me/rpc/request/+");
        guiTrangThai();
      } else {
        Serial.printf("THAT BAI (ma loi %d)\n", mqtt.state());
      }
    }
    return;
  }
  mqtt.loop();
  if (millis() - tGui > 5000) { tGui = millis(); guiTrangThai(); }   // gui dinh ky 5 giay
}

bool daNhan(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(30);
    if (digitalRead(pin) == LOW) { while (digitalRead(pin) == LOW) delay(5); return true; }
  }
  return false;
}

void inDem() {
  Serial.printf("   Dem: do=%d xanhDuong=%d xanhLa=%d khongXacDinh=%d | cho tai servo1=%d servo2=%d servo3=%d\n",
                dem[1], dem[2], dem[3], dem[0], soLuong(q[0]), soLuong(q[1]), soLuong(q[2]));
}

// ---------- Cam bien mau ----------
float docKenh(int s2, int s3) {
  digitalWrite(S2, s2); digitalWrite(S3, s3);
  delay(30);
  float tong = 0;
  for (int i = 0; i < 10; i++) {
    unsigned long xung = pulseIn(OUT, LOW, 50000);
    if (xung == 0) return 0;
    tong += xung;
  }
  return tong / 10.0;
}

int docMotLan() {
  float rawR = docKenh(LOW, LOW);
  float rawG = docKenh(HIGH, HIGH);
  float rawB = docKenh(LOW, HIGH);
  if (rawR == 0 || rawG == 0 || rawB == 0) { Serial.println("  ! Khong nhan duoc xung tu cam bien mau"); return 0; }
  float r = 1.0 / rawR, g = 1.0 / rawG, b = 1.0 / rawB, s = r + g + b;
  float R = r / s * 100, G = g / s * 100, B = b / s * 100;
  pR = R; pG = G; pB = B;
  int kq = 0;
  if (fabs(R - G) < TRUNG_TINH && fabs(R - B) < TRUNG_TINH && fabs(G - B) < TRUNG_TINH) kq = 0;
  else if (R > G * TROI && R > B * TROI) kq = 1;
  else if (B > R * TROI && B > G * TROI) kq = 2;
  else if (G > R * TROI && G > B * TROI) kq = 3;
  Serial.printf("  RAW R=%.0f G=%.0f B=%.0f | R%.1f%% G%.1f%% B%.1f%% => %s\n", rawR, rawG, rawB, R, G, B, TEN[kq]);
  return kq;
}

int phanLoai() {
  int a = docMotLan(), b = docMotLan();
  if (a == b) return a;
  int c = docMotLan();
  if (c == a || c == b) return c;
  return 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_START, INPUT); pinMode(BTN_MODE, INPUT); pinMode(BTN_RESET, INPUT);
  for (int i = 0; i < 3; i++) pinMode(IR_PIN[i], INPUT);
  pinMode(IR0, INPUT);
  pinMode(S2, OUTPUT); pinMode(S3, OUTPUT); pinMode(OUT, INPUT);
  ledcAttachChannel(MOTOR, 20000, 8, 0);
  ledcWrite(MOTOR, 0);
  for (int i = 0; i < 3; i++) {
    ledcAttachChannel(SV_PIN[i], 50, 14, SV_KENH[i]);
    servoWrite(SV_PIN[i], GOC_NGHI[i]);
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_TEN, WIFI_MK);
  tKetNoi = millis();
  mqtt.setServer(COREIOT_HOST, COREIOT_PORT);
  mqtt.setCallback(nhanLenh);
  mqtt.setBufferSize(512);
  Serial.println("=== BANG CHUYEN PHAN LOAI MAU + COREIOT ===");
}

void loop() {
  giuKetNoi();

  // Lenh tu dashboard
  if (lenh) {
    int l = lenh; lenh = 0;
    if (l == 1 && !chay) motor(true);
    else if (l == 2 && chay) motor(false);
    else if (l == 3) datCheDo(true);
    else if (l == 4) datCheDo(false);
    else if (l == 5) xoaDem();
  }

  // Nut nhan tai cho
  if (daNhan(BTN_START)) motor(!chay);
  if (daNhan(BTN_MODE)) datCheDo(!tuDong);
  if (daNhan(BTN_RESET)) xoaDem();

  // Tram doc mau
  bool v0 = digitalRead(IR0) == LOW;
  if (v0 && !ir0Truoc && chay && tuDong && millis() - tIR0 > 800) {
    delay(CHO_TRUOC_DUNG_MS);
    motorRaw(false);
    delay(ON_DINH_MS);
    Serial.println("> Co vat tai cam bien mau:");
    int loai = phanLoai();
    them(q[0], loai);
    mauVuaDoc = loai;
    Serial.printf("+ Ket qua: %s\n", TEN[loai]);
    guiTrangThai();
    motorRaw(true);
    tIR0 = millis();
  }
  ir0Truoc = v0;

  // Gat vat tai 3 servo
  for (int i = 0; i < 3; i++) {
    bool coVat = digitalRead(IR_PIN[i]) == LOW;
    if (coVat && !irTruoc[i] && millis() - tIR[i] > 300) {
      tIR[i] = millis();
      if (tuDong) {
        if (soLuong(q[i]) == 0) {
          Serial.printf("! IR%d thay vat nhung khong co vat nao dang cho\n", i + 1);
        } else {
          int loai = lay(q[i]);
          if (loai == i + 1) {
            servoWrite(SV_PIN[i], GOC_GAT[i]); tGat[i] = millis();
            dem[loai]++;
            Serial.printf("* Servo%d gat vat %s\n", i + 1, TEN[loai]); inDem();
            guiTrangThai();
          } else if (i < 2) {
            them(q[i + 1], loai);
          } else {
            dem[0]++;
            Serial.printf("- Vat %s xuong hop cuoi\n", TEN[loai]); inDem();
            guiTrangThai();
          }
        }
      }
    }
    irTruoc[i] = coVat;
  }

  for (int i = 0; i < 3; i++)
    if (tGat[i] && millis() - tGat[i] > GIU_GAT_MS) { servoWrite(SV_PIN[i], GOC_NGHI[i]); tGat[i] = 0; }
}