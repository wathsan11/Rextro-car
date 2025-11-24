#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>

MCUFRIEND_kbv tft;

// ===== COLOR PALETTE =====
#define BLACK      0x0000
#define BLUE       0x001F
#define RED        0xF800
#define DARK_RED   0x8800
#define GREEN      0x07E0
#define DARK_GREEN 0x03E0
#define CYAN       0x07FF
#define MAGENTA    0xF81F
#define YELLOW     0xFFE0
#define ORANGE     0xFD20
#define WHITE      0xFFFF
#define GREY       0x8410
#define DARK_GREY  0x4208
#define BMW_BLUE   0x1C9F

// ===== SENSOR PINS =====
int tempPin = A0;
int fuelPin = A1;
int neutralPin = 2;

// ===== ANIMATION =====
unsigned long lastBlink = 0;
bool blinkState = false;

void setup() {
  Serial.begin(9600);
  pinMode(neutralPin, INPUT_PULLUP);
  
  uint16_t ID = tft.readID();
  tft.begin(ID);
  tft.setRotation(1); // Landscape: 320x240
  tft.fillScreen(BLACK);
  
  drawStaticUI();
}

void loop() {
  // Read sensors
  int rawTemp = analogRead(tempPin);
  float tempC = (rawTemp * 5.0 / 1023.0) * 100;
  
  int rawFuel = analogRead(fuelPin);
  int fuelPct = map(rawFuel, 0, 1023, 0, 100);
  
  bool neutral = digitalRead(neutralPin) == LOW;
  
  // Update displays
  updateTemp(tempC);
  updateFuel(fuelPct);
  updateNeutral(neutral);
  
  // Blink state for warnings
  if (millis() - lastBlink > 500) {
    blinkState = !blinkState;
    lastBlink = millis();
  }
  
  delay(200);
}

// ========================================
// STATIC UI ELEMENTS
// ========================================
void drawStaticUI() {
  // Header bar
  tft.fillRect(0, 0, 320, 30, DARK_GREY);
  tft.drawFastHLine(0, 0, 320, BMW_BLUE);
  tft.drawFastHLine(0, 29, 320, BMW_BLUE);
  
  // Title
  tft.setTextSize(2);
  tft.setTextColor(WHITE);
  tft.setCursor(90, 8);
  tft.print("BMW DASHBOARD");
  
  // Temperature section
  tft.drawRoundRect(5, 35, 310, 60, 8, BMW_BLUE);
  tft.setTextSize(2);
  tft.setTextColor(ORANGE);
  tft.setCursor(15, 45);
  tft.print("ENGINE TEMP");
  
  // Fuel section
  tft.drawRoundRect(5, 100, 310, 60, 8, BMW_BLUE);
  tft.setTextSize(2);
  tft.setTextColor(CYAN);
  tft.setCursor(15, 110);
  tft.print("FUEL LEVEL");
  
  // Neutral section
  tft.drawRoundRect(5, 165, 310, 70, 8, BMW_BLUE);
  tft.setTextSize(2);
  tft.setTextColor(GREEN);
  tft.setCursor(15, 175);
  tft.print("GEAR STATUS");
}

// ========================================
// TEMPERATURE DISPLAY
// ========================================
void updateTemp(float tempC) {
  tempC = constrain(tempC, 0, 120);
  
  // Determine color based on temperature
  uint16_t tempColor;
  if (tempC >= 90) {
    tempColor = RED;
  } else if (tempC >= 70) {
    tempColor = YELLOW;
  } else {
    tempColor = GREEN;
  }
  
  // Clear previous value
  tft.fillRect(15, 65, 200, 25, BLACK);
  
  // Display temperature
  tft.setTextSize(3);
  tft.setTextColor(tempColor);
  tft.setCursor(15, 65);
  tft.print((int)tempC);
  tft.setTextSize(2);
  tft.print("oC");
  
  // Status text
  tft.setTextSize(1);
  tft.setCursor(120, 75);
  if (tempC >= 90) {
    tft.setTextColor(RED);
    tft.print("OVERHEATING!");
  } else if (tempC >= 70) {
    tft.setTextColor(YELLOW);
    tft.print("WARM");
  } else {
    tft.setTextColor(GREEN);
    tft.print("NORMAL");
  }
  
  // Progress bar
  int barWidth = map((int)tempC, 0, 120, 0, 280);
  tft.fillRect(220, 65, 85, 25, DARK_GREY);
  tft.drawRect(220, 65, 85, 25, GREY);
  
  // Gradient bar
  for (int i = 0; i < min(barWidth, 83); i++) {
    uint16_t color = interpolateColor(GREEN, RED, i, 83);
    tft.fillRect(221 + (i * 83 / 280), 66, 1, 23, color);
  }
}

// ========================================
// FUEL DISPLAY
// ========================================
void updateFuel(int fuelPct) {
  fuelPct = constrain(fuelPct, 0, 100);
  
  // Determine color
  uint16_t fuelColor;
  bool critical = false;
  
  if (fuelPct <= 20) {
    fuelColor = RED;
    critical = true;
  } else if (fuelPct <= 50) {
    fuelColor = YELLOW;
  } else {
    fuelColor = GREEN;
  }
  
  // Blink if critical
  if (critical && blinkState) {
    fuelColor = WHITE;
  }
  
  // Clear previous value
  tft.fillRect(15, 130, 200, 25, BLACK);
  
  // Display fuel percentage
  tft.setTextSize(3);
  tft.setTextColor(fuelColor);
  tft.setCursor(15, 130);
  tft.print(fuelPct);
  tft.setTextSize(2);
  tft.print("%");
  
  // Status text
  tft.setTextSize(1);
  tft.setCursor(120, 140);
  if (fuelPct <= 20) {
    tft.setTextColor(RED);
    tft.print("REFUEL NOW!");
  } else if (fuelPct <= 50) {
    tft.setTextColor(YELLOW);
    tft.print("LOW FUEL");
  } else {
    tft.setTextColor(GREEN);
    tft.print("SUFFICIENT");
  }
  
  // Fuel bar
  int barWidth = map(fuelPct, 0, 100, 0, 83);
  tft.fillRect(220, 130, 85, 25, DARK_GREY);
  tft.drawRect(220, 130, 85, 25, GREY);
  
  // Gradient bar (red to green)
  for (int i = 0; i < barWidth; i++) {
    uint16_t color = interpolateColor(RED, GREEN, i, 83);
    tft.fillRect(221 + i, 131, 1, 23, color);
  }
  
  // Tank indicator labels
  tft.setTextSize(1);
  tft.setTextColor(GREY);
  tft.setCursor(222, 156);
  tft.print("E");
  tft.setCursor(290, 156);
  tft.print("F");
}

// ========================================
// NEUTRAL DISPLAY
// ========================================
void updateNeutral(bool neutral) {
  // Clear previous display
  tft.fillRect(15, 195, 290, 35, BLACK);
  
  if (neutral) {
    // Large "N" indicator
    tft.fillRoundRect(120, 195, 80, 35, 8, DARK_GREEN);
    tft.drawRoundRect(120, 195, 80, 35, 8, GREEN);
    
    tft.setTextSize(4);
    tft.setTextColor(GREEN);
    tft.setCursor(142, 198);
    tft.print("N");
    
    // Status text
    tft.setTextSize(2);
    tft.setTextColor(GREEN);
    tft.setCursor(15, 203);
    tft.print("NEUTRAL");
  } else {
    // Drive mode indicator
    tft.fillRoundRect(120, 195, 80, 35, 8, DARK_GREY);
    tft.drawRoundRect(120, 195, 80, 35, 8, GREY);
    
    tft.setTextSize(4);
    tft.setTextColor(CYAN);
    tft.setCursor(142, 198);
    tft.print("D");
    
    // Status text
    tft.setTextSize(2);
    tft.setTextColor(CYAN);
    tft.setCursor(15, 203);
    tft.print("IN GEAR");
  }
}

// ========================================
// UTILITY FUNCTION
// ========================================
uint16_t interpolateColor(uint16_t color1, uint16_t color2, int pos, int total) {
  uint8_t r1 = (color1 >> 11) & 0x1F;
  uint8_t g1 = (color1 >> 5) & 0x3F;
  uint8_t b1 = color1 & 0x1F;
  
  uint8_t r2 = (color2 >> 11) & 0x1F;
  uint8_t g2 = (color2 >> 5) & 0x3F;
  uint8_t b2 = color2 & 0x1F;
  
  uint8_t r = r1 + ((r2 - r1) * pos) / total;
  uint8_t g = g1 + ((g2 - g1) * pos) / total;
  uint8_t b = b1 + ((b2 - b1) * pos) / total;
  
  return (r << 11) | (g << 5) | b;
}
