#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MPU6050_light.h>
#include <DHT.h>
#include <Preferences.h>
#include <math.h>

// ===== PINOUT =====
const int I2C_SDA_PIN = 7;
const int I2C_SCL_PIN = 6;
const int DHT_PIN     = 3;
const int BUTTON_ONE_PIN = 4; // D2
const int BUTTON_TWO_PIN = 5; // D3
const uint8_t OLED_ADDRESS = 0x3C;
const uint8_t MPU_ADDRESS  = 0x68;

// ===== SHAKE =====
const float SHAKE_RAW_THRESHOLD = 12000.0f;
const uint8_t SHAKE_CONFIRM_COUNT = 2;      
const uint16_t SHAKE_SAMPLE_MS = 40;
const uint16_t SHAKE_COOLDOWN_MS = 1000;
const int SHAKE_MOOD_CHANGE = -18;           
const uint32_t ANGRY_DURATION_MS = 8000;     

// ===== TILT MENU =====
const float MENU_TILT_LIMIT = 0.35f;
const float MENU_CENTER_DEADZONE = 0.07f;
const bool SWAP_MPU_AXES = false;
const float MENU_X_DIRECTION = 1.0f;
const float MENU_Y_DIRECTION = -1.0f;

// ===== TEMPERATURE =====
const float TEMP_FROSTBITE_C = 15.0f;
const float TEMP_COLD_C = 23.0f;
const float TEMP_HOT_C = 30.0f;
const uint32_t TEMP_MOOD_TICK_MS = 8000;
const int TEMP_MOOD_COLD = -1, TEMP_MOOD_HOT = -2, TEMP_MOOD_EXTREME = -4, TEMP_MOOD_COMFORT = 1;

// ===== PET =====
const int STARTING_MOOD = 70, STARTING_STAMINA = 75, STARTING_SWEETS = 65;
const bool USE_DHT11 = true;

const int PET_W = 48; 
const int PET_H = 48;
const int FLOAT_AMPLITUDE = 5;
const uint16_t HOP_INTERVAL_MS = 2200;
const uint16_t HOP_PRE_MS = 140, HOP_AIR_MS = 380;
const int HOP_HEIGHT = 12;
const uint32_t TEACH_DURATION_MS = 48000;
const uint16_t PRAISE_DURATION_MS = 1600;
const uint16_t TICKLE_LAP_MS = 800;
const uint8_t TICKLE_LAP_COUNT = 2;
const uint32_t SLEEP_DURATION_MS = 10000; // 10 Seconds

// ===== MENU =====
enum PetReaction { TEACH_REACTION, TICKLE_REACTION, SNACK_REACTION, PRAISE_REACTION };
struct MenuItem { const char *label; int mood, stam, swt; PetReaction r; };
const MenuItem MENU_ITEMS[] = {
  {"TEACH",  4, -6, -2, TEACH_REACTION},
  {"TICKLE", 10, -9, -1, TICKLE_REACTION},
  {"SNACK",  2,  4, 18, SNACK_REACTION},
  {"PRAISE", 8,  0,  0, PRAISE_REACTION},
};
const int MENU_ITEM_COUNT = sizeof(MENU_ITEMS)/sizeof(MENU_ITEMS[0]);

// ===== 64x64 SPRITE =====
const uint8_t PROGMEM PET_SPRITE[] = {
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x0F,0xFF,0xFF,0xF0,0x00,0x00,
  0x00,0x00,0x7F,0xFF,0xFF,0xFE,0x00,0x00, 0x00,0x01,0xFF,0xFF,0xFF,0xFF,0x80,0x00,
  0x00,0x07,0xFF,0xFF,0xFF,0xFF,0xE0,0x00, 0x00,0x1F,0xFF,0xFF,0xFF,0xFF,0xF8,0x00,
  0x00,0x3F,0xFF,0xFF,0xFF,0xFF,0xFC,0x00, 0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFE,0x00,
  0x01,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x80, 0x03,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0,
  0x03,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0, 0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xE0,
  0x0F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF0, 0x0F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF0,
  0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8, 0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC, 0x3F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC,
  0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8, 0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,
  0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8, 0x0F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF0,
  0x0F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF0, 0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xE0,
  0x03,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0, 0x03,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0,
  0x01,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x80, 0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,
  0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFE,0x00, 0x00,0x3F,0xFF,0xFF,0xFF,0xFF,0xFC,0x00,
  0x00,0x1F,0xFF,0xFF,0xFF,0xFF,0xF8,0x00, 0x00,0x0F,0xFF,0xFF,0xFF,0xFF,0xF0,0x00,
  0x00,0x07,0x80,0x00,0x00,0x01,0xE0,0x00, 0x00,0x0F,0xC0,0x00,0x00,0x03,0xF0,0x00,
  0x00,0x0E,0x00,0x00,0x00,0x00,0x70,0x00, 0x00,0x1C,0x00,0x00,0x00,0x00,0x38,0x00,
  0x00,0x30,0x00,0x00,0x00,0x00,0x0C,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};

const int SCREEN_W = 128, SCREEN_H = 64;
const int MENU_CX = 64, MENU_CY = 32;
const int MENU_ITEM_X[] = {64, 108, 64, 20};
const int MENU_ITEM_Y[] = {12, 32, 53, 32};
const int MENU_BALL_RX = 37, MENU_BALL_RY = 22;
const uint16_t BTN_DEBOUNCE_MS = 30, MPU_READ_MS = 30, DHT_READ_MS = 2200;

// ===== GLOBALS =====
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
MPU6050 mpu(Wire);
DHT dht(DHT_PIN, DHT11);
Preferences prefs;

struct PetState { int mood, stamina, sweets; };
struct Btn { int pin; bool stable, lastRaw; uint32_t lastChange; };
enum View { PET_VIEW, MENU_VIEW, STATS_VIEW, EXPLODE_VIEW };
enum Face { FACE_NEUTRAL, FACE_HAPPY, FACE_ANGRY, FACE_SLEEPY, FACE_SURPRISED };

PetState pet = {STARTING_MOOD, STARTING_STAMINA, STARTING_SWEETS};
Btn b1 = {BUTTON_ONE_PIN, HIGH, HIGH, 0};
Btn b2 = {BUTTON_TWO_PIN, HIGH, HIGH, 0};
View currentView = PET_VIEW;

bool mpuFound = false, dhtFound = false;
float ax = 0, ay = 0, az = 9.81f;
float temperatureC = NAN, humidity = NAN;
float menuBallX = MENU_CX, menuBallY = MENU_CY;
float menuCenterAx = 0, menuCenterAy = 0;
int selectedMenuItem = -1;
uint32_t lastMpuRead = 0, lastDhtRead = 0, lastShake = 0;
uint32_t angryUntil = 0, jumpStart = 0;
uint32_t teachingUntil = 0, praiseEnd = 0, tickleStart = 0;
int teachingPetX = 0;
uint32_t lastTempTick = 0;
int lastTempBucket = 1;
uint8_t shakeConfirm = 0;
uint32_t lastShakeSample = 0;
uint32_t nextAutoHop = 0;
uint32_t blinkUntil = 0, nextBlink = 0;
uint32_t sleepUntil = 0;
uint32_t explodeStart = 0;

int clampI(int v, int lo, int hi) { return constrain(v, lo, hi); }

int tempBucket() {
  if (isnan(temperatureC)) return 1;
  if (temperatureC < TEMP_FROSTBITE_C) return 0;
  if (temperatureC < TEMP_COLD_C) return 1;
  if (temperatureC > TEMP_HOT_C) return 3;
  return 2;
}

uint16_t floatStepMs() {
  int speedMult = map(pet.stamina, 0, 100, 3, 1); 
  if (pet.stamina == 0) return 0;
  return 110 * speedMult;
}

uint16_t hopInterval() {
  int b = tempBucket();
  int base = 2200;
  if (b == 0 || b == 1) base = 3500;
  if (b == 3) base = 1500;
  return base * map(pet.stamina, 0, 100, 2, 1);
}

void changePet(int m, int s, int sw) {
  pet.mood = clampI(pet.mood + m, 0, 100);
  pet.stamina = clampI(pet.stamina + s, 0, 100);
  pet.sweets = clampI(pet.sweets + sw, 0, 100);
  
  if (pet.stamina == 0 && sleepUntil == 0) {
    sleepUntil = millis() + SLEEP_DURATION_MS;
  } else if (pet.stamina > 0 && sleepUntil != 0) {
    sleepUntil = 0;
  }
  
  if (pet.mood <= 0 && currentView != EXPLODE_VIEW) {
    currentView = EXPLODE_VIEW;
    explodeStart = millis();
  }
}

void loadPet() {
  prefs.begin("koro", false);
  pet.mood = prefs.getInt("mood", STARTING_MOOD);
  pet.stamina = prefs.getInt("stam", STARTING_STAMINA);
  pet.sweets = prefs.getInt("swts", STARTING_SWEETS);
}
void savePet() {
  prefs.putInt("mood", pet.mood);
  prefs.putInt("stam", pet.stamina);
  prefs.putInt("swts", pet.sweets);
}

void setupBtn(Btn &b) {
  pinMode(b.pin, INPUT_PULLUP);
  b.stable = digitalRead(b.pin);
  b.lastRaw = b.stable;
  b.lastChange = millis();
}
bool pressed(Btn &b) {
  bool raw = digitalRead(b.pin);
  uint32_t now = millis();
  if (raw != b.lastRaw) { b.lastRaw = raw; b.lastChange = now; }
  if (raw != b.stable && now - b.lastChange >= BTN_DEBOUNCE_MS) {
    b.stable = raw;
    return b.stable == LOW;
  }
  return false;
}

void updateMpu() {
  if (!mpuFound || millis() - lastMpuRead < MPU_READ_MS) return;
  lastMpuRead = millis();
  mpu.update();
  ax = mpu.getAccX() * 9.80665f;
  ay = mpu.getAccY() * 9.80665f;
  az = mpu.getAccZ() * 9.80665f;
}

void updateDht() {
  if (!dhtFound || millis() - lastDhtRead < DHT_READ_MS) return;
  lastDhtRead = millis();
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h)) humidity = h;
  if (!isnan(t)) temperatureC = t;
}

void updateShake() {
  if (!mpuFound || currentView != PET_VIEW || sleepUntil > millis()) { shakeConfirm = 0; return; }
  uint32_t now = millis();
  if (now - lastShakeSample < SHAKE_SAMPLE_MS) return;
  lastShakeSample = now;

  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDRESS, 6, true);
  
  if (Wire.available() == 6) {
    int16_t rawX = (Wire.read() << 8) | Wire.read();
    int16_t rawY = (Wire.read() << 8) | Wire.read();
    int16_t rawZ = (Wire.read() << 8) | Wire.read();
    
    float mag = sqrt((float)rawX*rawX + (float)rawY*rawY + (float)rawZ*rawZ);
    float dev = fabs(mag - 16384.0f);

    if (dev >= SHAKE_RAW_THRESHOLD) shakeConfirm++;
    else shakeConfirm = 0;

    if (shakeConfirm >= SHAKE_CONFIRM_COUNT && now - lastShake >= SHAKE_COOLDOWN_MS) {
      shakeConfirm = 0;
      lastShake = now;
      teachingUntil = 0;
      angryUntil = now + ANGRY_DURATION_MS;
      changePet(SHAKE_MOOD_CHANGE, 3, 0);
      savePet();
    }
  }
}

void updateTemp() {
  uint32_t now = millis();
  if (now - lastTempTick < TEMP_MOOD_TICK_MS) return;
  lastTempTick = now;
  int b = tempBucket();
  int md = 0;
  if (b == 0) md = TEMP_MOOD_EXTREME;
  else if (b == 1) md = TEMP_MOOD_COLD;
  else if (b == 3) md = TEMP_MOOD_HOT;
  else md = TEMP_MOOD_COMFORT;

  if (b == 2 && (isTeaching() || isTickleRunning())) return;
  int om = pet.mood;
  changePet(md, -1, 0);
  if (pet.mood != om) savePet();
}

int floatingX(uint32_t now) {
  if (sleepUntil > now) return 10; 
  int farthest = 75 - PET_W; 
  uint32_t trip = farthest * 2;
  uint16_t stepMs = floatStepMs();
  if (stepMs == 0) return 0;
  uint32_t step = (now / stepMs) % trip;
  return step <= farthest ? step : trip - step;
}

uint32_t tickleDuration() { return (uint32_t)TICKLE_LAP_MS * TICKLE_LAP_COUNT; }
bool isTeaching() { return teachingUntil && millis() < teachingUntil; }
bool isTickleRunning() { return tickleStart && millis() - tickleStart < tickleDuration(); }

int tickleX(uint32_t now) {
  int farthest = 75 - PET_W;
  uint32_t age = (now - tickleStart) % TICKLE_LAP_MS;
  float p = (float)age / TICKLE_LAP_MS;
  return p < 0.5f ? (int)(p * 2 * farthest) : (int)((1 - p) * 2 * farthest);
}

void updateTimers() {
  if (teachingUntil && !isTeaching()) teachingUntil = 0;
  if (tickleStart && !isTickleRunning()) tickleStart = 0;
  if (sleepUntil > 0 && millis() > sleepUntil) sleepUntil = 0;
}

void updateMenuBall() {
  float xt = ax / 9.80665f - menuCenterAx;
  float yt = ay / 9.80665f - menuCenterAy;
  if (SWAP_MPU_AXES) { float t = xt; xt = yt; yt = t; }
  xt = constrain(xt * MENU_X_DIRECTION, -MENU_TILT_LIMIT, MENU_TILT_LIMIT);
  yt = constrain(yt * MENU_Y_DIRECTION, -MENU_TILT_LIMIT, MENU_TILT_LIMIT);
  float tx = MENU_CX + (xt / MENU_TILT_LIMIT) * MENU_BALL_RX;
  float ty = MENU_CY + (yt / MENU_TILT_LIMIT) * MENU_BALL_RY;
  menuBallX += (tx - menuBallX) * 0.22f;
  menuBallY += (ty - menuBallY) * 0.22f;
  if (fabsf(xt) < MENU_CENTER_DEADZONE && fabsf(yt) < MENU_CENTER_DEADZONE) selectedMenuItem = -1;
  else if (fabsf(xt) > fabsf(yt)) selectedMenuItem = xt > 0 ? 1 : 3;
  else selectedMenuItem = yt > 0 ? 2 : 0;
}

void openMenu() {
  if (sleepUntil > millis()) {
    sleepUntil = 0;
    changePet(0, 15, 0);
    savePet();
    return;
  }
  currentView = MENU_VIEW;
  selectedMenuItem = -1;
  menuBallX = MENU_CX;
  menuBallY = MENU_CY;
  menuCenterAx = ax / 9.80665f;
  menuCenterAy = ay / 9.80665f;
}

void chooseMenuItem() {
  if (selectedMenuItem == -1) return;
  const MenuItem &it = MENU_ITEMS[selectedMenuItem];
  changePet(it.mood, it.stam, it.swt);
  savePet();
  uint32_t now = millis();
  teachingUntil = 0; praiseEnd = 0; tickleStart = 0;
  if (it.r == TEACH_REACTION) {
    jumpStart = 0;
    teachingPetX = floatingX(now);
    teachingUntil = now + TEACH_DURATION_MS;
  } else if (it.r == TICKLE_REACTION) {
    jumpStart = 0;
    tickleStart = now;
    praiseEnd = now + tickleDuration();
  } else {
    jumpStart = now;
    if (it.r == PRAISE_REACTION) praiseEnd = now + PRAISE_DURATION_MS;
  }
  currentView = PET_VIEW;
}

void handleButtons() {
  if (currentView == EXPLODE_VIEW) return;

  if (pressed(b1)) {
    if (currentView == MENU_VIEW) chooseMenuItem();
    else openMenu();
  }
  if (pressed(b2)) {
    if (currentView == MENU_VIEW) { currentView = PET_VIEW; }
    else if (currentView == PET_VIEW) { currentView = STATS_VIEW; }
    else { currentView = PET_VIEW; }
  }
}

// ===== DRAWING =====
void drawFace(int ox, int oy, int w, int h, Face face, bool blink) {
  int eyeY = oy + h * 3 / 8;
  int eyeSeparation = w / 5;
  int leftEyeX = ox + w/2 - eyeSeparation;
  int rightEyeX = ox + w/2 + eyeSeparation;
  
  if (blink || face == FACE_SLEEPY) {
    display.drawLine(leftEyeX - 4, eyeY, leftEyeX + 4, eyeY, SSD1306_BLACK);
    display.drawLine(rightEyeX - 4, eyeY, rightEyeX + 4, eyeY, SSD1306_BLACK);
  } else {
    switch (face) {
      case FACE_ANGRY:
        display.drawLine(leftEyeX - 4, eyeY - 4, leftEyeX + 4, eyeY - 1, SSD1306_BLACK);
        display.drawLine(rightEyeX + 4, eyeY - 4, rightEyeX - 4, eyeY - 1, SSD1306_BLACK);
        display.fillRect(leftEyeX - 2, eyeY, 4, 2, SSD1306_BLACK);
        display.fillRect(rightEyeX - 2, eyeY, 4, 2, SSD1306_BLACK);
        break;
      case FACE_HAPPY:
        display.drawCircle(leftEyeX, eyeY, 3, SSD1306_BLACK);
        display.drawCircle(rightEyeX, eyeY, 3, SSD1306_BLACK);
        break;
      default: 
        display.fillCircle(leftEyeX, eyeY, 2, SSD1306_BLACK);
        display.fillCircle(rightEyeX, eyeY, 2, SSD1306_BLACK);
    }
  }

  int mouthY = oy + h * 6 / 10;
  int mW = w * 5 / 10; 
  int cx = ox + w / 2;

  // Simple, guaranteed non-glitching mouth logic
  if (face == FACE_ANGRY) {
    // Angry Frown
    display.drawLine(cx - mW/2, mouthY + 3, cx, mouthY, SSD1306_BLACK);
    display.drawLine(cx, mouthY, cx + mW/2, mouthY + 3, SSD1306_BLACK);
  } else {
    // Happy Smile (Simple rectangle with teeth)
    display.drawRect(cx - mW/2, mouthY, mW, 6, SSD1306_BLACK);
    for (int i = -mW/2 + 3; i < mW/2; i += 4) {
      display.drawLine(cx + i, mouthY, cx + i, mouthY + 6, SSD1306_BLACK);
    }
  }
}

void drawOutfit(int ox, int oy, int w, int h, int temp) {
  if (temp < TEMP_COLD_C) {
    display.drawRoundRect(ox + w/4, oy + h*8/10, w/2, 6, 2, SSD1306_BLACK);
    display.drawLine(ox + w/2, oy + h*8/10 + 6, ox + w/2 + 4, oy + h*8/10 + 10, SSD1306_BLACK);
  }
}

void drawKoro(int px, int py, float sx, float sy, Face face, bool blink) {
  int w = (int)(PET_W * sx);
  int h = (int)(PET_H * sy);
  int ox = px + (PET_W - w) / 2;
  int oy = py + (PET_H - h);

  for (int dy = 0; dy < h; dy++) {
    int sy_src = (int)((float)dy / sy);
    if (sy_src < 0 || sy_src >= PET_H) continue;
    for (int dx = 0; dx < w; dx++) {
      int sx_src = (int)((float)dx / sx);
      if (sx_src < 0 || sx_src >= PET_W) continue;
      int byteIdx = sy_src * 8 + (sx_src >> 3);
      uint8_t bit = 0x80 >> (sx_src & 7);
      if (pgm_read_byte(&PET_SPRITE[byteIdx]) & bit)
        display.drawPixel(ox + dx, oy + dy, SSD1306_WHITE);
    }
  }

  drawFace(ox, oy, w, h, face, blink);
  drawOutfit(ox, oy, w, h, (int)temperatureC);
}

void drawPraiseText(uint32_t now, int px, int py) {
  if (now >= praiseEnd) return;
  float p = 1.0f - (float)(praiseEnd - now) / PRAISE_DURATION_MS;
  int rise = (int)(p * 18);
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(px + 10, py - 6 - rise); display.print("Nufu");
  display.setCursor(px + 30, py - 10 - rise/2); display.print("Nyu?");
}

void drawSpeedLines(uint32_t now, int px, int py) {
  int off = (now / 25) % 6;
  for (int i = 0; i < 3; i++) {
    int y = py + 15 + i * 8 + off - 3;
    display.drawLine(px - 10, y, px - 2, y, SSD1306_WHITE);
  }
}

void drawTeachingText(uint32_t now, int px, int py) {
  int wob = (int)(sinf(now / 200.0f) * 2);
  display.drawRect(px + 6, py - 16 + wob, 24, 12, SSD1306_WHITE);
  display.drawLine(px + 8, py - 13 + wob, px + 26, py - 13 + wob, SSD1306_WHITE);
}

Face chooseFace(uint32_t now) {
  if (sleepUntil > now) return FACE_SLEEPY; 
  if (now < angryUntil) return FACE_ANGRY; 
  
  // Only Smile and Angry are used now.
  if (pet.mood < 40) return FACE_ANGRY;
  if (pet.stamina < 20) return FACE_SLEEPY;
  
  return FACE_HAPPY; // Default to happy for mood >= 40
}

// LONGER TEMPERATURE METER
void drawTempMeter() {
  int x = 112, y = 14, w = 8, h = 30; 
  
  display.fillRect(x - 8, y - 12, w + 10, h + 18, SSD1306_BLACK);
  
  display.drawRect(x, y, w, h, SSD1306_WHITE);
  display.fillCircle(x + w/2, y + h + 2, 3, SSD1306_WHITE); 
  
  if (!isnan(temperatureC)) {
    int fillH = map(constrain((int)temperatureC, 10, 40), 10, 40, 0, h - 2);
    if(fillH > 0) display.fillRect(x + 1, y + h - 1 - fillH, w - 2, fillH, SSD1306_WHITE);
    display.fillCircle(x + w/2, y + h + 2, 2, SSD1306_WHITE); 
    
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x - 8, y - 10);
    display.print((int)temperatureC);
    display.print("C");
  } else {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x - 8, y - 10);
    display.print("--C");
  }
}

void drawExplode(uint32_t now) {
  display.clearDisplay();
  uint32_t age = now - explodeStart;
  int radius = age / 4;
  int cx = SCREEN_W / 2;
  int cy = SCREEN_H / 2;
  
  if(age < 100) {
    display.fillScreen(SSD1306_WHITE);
  } else {
    for(int i=0; i<12; i++) {
      int angle = i * 30;
      int px = cx + cos(angle * PI / 180.0) * radius;
      int py = cy + sin(angle * PI / 180.0) * radius;
      if(age % 200 < 100) display.fillRect(px-2, py-2, 4, 4, SSD1306_WHITE);
    }
  }
  
  if (age > 2000) {
    pet.mood = STARTING_MOOD;
    pet.stamina = STARTING_STAMINA;
    pet.sweets = STARTING_SWEETS;
    sleepUntil = 0;
    savePet();
    currentView = PET_VIEW;
  }
}

void drawPet() {
  display.clearDisplay();
  uint32_t now = millis();

  if (currentView == EXPLODE_VIEW) {
    drawExplode(now);
    return;
  }

  int px = isTeaching() ? teachingPetX : floatingX(now);
  if (isTickleRunning()) px = tickleX(now);
  int baseY = (SCREEN_H - PET_H) / 2 + 2;
  int py = baseY + (int)(sinf(now / 400.0f) * FLOAT_AMPLITUDE);

  if (now < angryUntil) {
    px += (int)(sinf(now / 18.0f) * 5);
    py += (int)(cosf(now / 15.0f) * 2);
  }

  if (sleepUntil > now) {
    py += 12; 
  }

  float sx = 1.0f, sy = 1.0f;
  bool jumping = false;
  if (!isTeaching() && jumpStart && sleepUntil < now) {
    uint32_t age = now - jumpStart;
    if (age < HOP_PRE_MS) {
      sx = 1.0f + 0.10f * sinf(age / 30.0f);
      sy = 1.0f - 0.10f * sinf(age / 30.0f);
    } else if (age < HOP_PRE_MS + HOP_AIR_MS) {
      jumping = true;
      float p = (float)(age - HOP_PRE_MS) / HOP_AIR_MS;
      py -= (int)(sinf(p * PI) * HOP_HEIGHT);
      sx = 1.0f - 0.15f * sinf(p * PI);
      sy = 1.0f + 0.15f * sinf(p * PI);
    } else jumpStart = 0;
  }

  if (!jumping && !isTeaching() && !isTickleRunning() && sleepUntil < now) {
    if (now >= nextAutoHop) {
      jumpStart = now;
      nextAutoHop = now + hopInterval() + random(-600, 600);
    }
  }

  if (now >= nextBlink) { blinkUntil = now + 120; nextBlink = now + 2600 + random(-500, 500); }
  bool blink = now < blinkUntil;

  Face face = chooseFace(now);
  px = constrain(px, 0, 75 - PET_W); 
  
  drawKoro(px, py, sx, sy, face, blink);
  drawTempMeter();

  if (sleepUntil > now) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(px + PET_W - 5, py - 10 - ((now/500)%10));
    display.print("Z");
    display.setCursor(px + PET_W + 2, py - 14 - ((now/600)%10));
    display.print("z");
  } else if (isTickleRunning() || isTeaching()) {
    drawSpeedLines(now, px, py);
  }
  
  if (isTeaching()) drawTeachingText(now, px, py);
  drawPraiseText(now, px, py);
  
  if (temperatureC < TEMP_FROSTBITE_C && !isnan(temperatureC)) {
    for(int i=0; i<3; i++) {
       display.drawPixel(random(0, 75), random(0, SCREEN_H), SSD1306_WHITE);
    }
  }
}

void drawMenuItem(int item) {
  const int w = 37, h = 12;
  int bx = MENU_ITEM_X[item] - w/2;
  int by = MENU_ITEM_Y[item] - h/2;
  bool sel = (item == selectedMenuItem);
  if (sel) {
    display.fillRoundRect(bx, by, w, h, 3, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.drawRoundRect(bx, by, w, h, 3, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }
  display.setTextSize(1);
  int len = strlen(MENU_ITEMS[item].label);
  display.setCursor(MENU_ITEM_X[item] - len * 3, MENU_ITEM_Y[item] - 3);
  display.print(MENU_ITEMS[item].label);
  display.setTextColor(SSD1306_WHITE);
}

void drawMenu() {
  display.clearDisplay();
  display.drawLine(0, 0, SCREEN_W - 1, SCREEN_H - 1, SSD1306_WHITE);
  display.drawLine(0, SCREEN_H - 1, SCREEN_W - 1, 0, SSD1306_WHITE);
  for (int i = 0; i < MENU_ITEM_COUNT; i++) drawMenuItem(i);
  display.drawCircle(MENU_CX, MENU_CY, 11, SSD1306_WHITE);
  display.fillCircle((int)menuBallX, (int)menuBallY, 4, SSD1306_WHITE);
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 56); display.print("D2=OK D3=back");
}

void drawStatBar(int y, const char *label, int value) {
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, y); display.print(label);
  display.drawRect(48, y, 57, 8, SSD1306_WHITE);
  display.fillRect(49, y+1, map(value, 0, 100, 0, 55), 6, SSD1306_WHITE);
  display.setCursor(109, y); display.print(value);
}

void drawStats() {
  display.clearDisplay();
  drawStatBar(5, "MOOD", pet.mood);
  drawStatBar(20, "STAM", pet.stamina);
  drawStatBar(35, "SWTS", pet.sweets);
  display.setCursor(4, 48); display.print("TARGET:1");
  display.setCursor(4, 55);
  if (!isnan(temperatureC)) { display.print("T"); display.print((int)temperatureC); display.print("C "); }
  else display.print("T-- ");
  if (!isnan(humidity)) { display.print("H"); display.print((int)humidity); display.print("%"); }
  else display.print("H--");
}

void drawCurrentView() {
  if (currentView == MENU_VIEW) drawMenu();
  else if (currentView == STATS_VIEW) drawStats();
  else drawPet();
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, 100000);
  setupBtn(b1); setupBtn(b2);
  loadPet();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED FAIL"); while (true) delay(10);
  }
  display.ssd1306_command(SSD1306_DISPLAYON);
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(0xFF);

  if (mpu.begin() == 0) {
    delay(1000);
    mpuFound = true;
  }

  if (USE_DHT11) { dht.begin(); dhtFound = true; }

  randomSeed(analogRead(0));
  nextAutoHop = millis() + 3000;
  nextBlink = millis() + 1500;
  drawCurrentView();
}

void loop() {
  updateMpu();
  updateDht();
  updateShake();
  updateTemp();
  updateTimers();
  handleButtons();
  if (currentView == MENU_VIEW) updateMenuBall();
  drawCurrentView();
  delay(16);
}
