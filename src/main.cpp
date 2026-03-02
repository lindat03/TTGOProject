#include <TFT_eSPI.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();

#define BG_COLOR TFT_BLACK
#define TEXT_COLOR 0x07E0
#define DIM_COLOR 0x0300
#define REC_COLOR TFT_RED
#define SCAN_COLOR 0x07E0
#define SCREEN_W 135
#define SCREEN_H 240

String currentID = "";
String nextID = "";
unsigned long lastUpdate = 0;
unsigned long nextInterval = 0;
unsigned long recBlinkTimer = 0;
bool recVisible = true;

unsigned long glitchTimer = 0;
bool inGlitch = false;
int glitchCharPos = 0;
char glitchChar = ' ';

// Forward declarations
String generateID();
void drawStaticOverlay();
void drawRecIndicator();
void drawTimestamp(unsigned long now);
void drawCentralText(String id, bool scanning);
void eraseCentralText();
void blinkTransition();
void triggerGlitch();
void restoreGlitch();

void setup()
{
  randomSeed(analogRead(0));
  tft.init();
  tft.setRotation(0); // vertical
  tft.fillScreen(BG_COLOR);
  currentID = generateID();
  nextInterval = random(2000, 5001);
  lastUpdate = millis();
  drawStaticOverlay();
  drawCentralText(currentID, false);
}

void loop()
{
  unsigned long now = millis();

  if (now - recBlinkTimer > 800)
  {
    recVisible = !recVisible;
    drawRecIndicator();
    recBlinkTimer = now;
  }

  drawTimestamp(now);

  if (!inGlitch && random(0, 300) == 0)
    triggerGlitch();
  if (inGlitch && now > glitchTimer)
    restoreGlitch();

  if (now - lastUpdate > nextInterval)
  {
    nextID = generateID();
    blinkTransition();
    currentID = nextID;
    nextInterval = random(2000, 5001);
    lastUpdate = millis();
  }

  delay(30);
}

String generateID()
{
  String id = "";
  id += (char)('a' + random(0, 26));
  id += (char)('a' + random(0, 26));
  id += (char)('0' + random(0, 10));
  id += (char)('0' + random(0, 10));
  id += (char)('0' + random(0, 10));
  id += (char)('0' + random(0, 10));
  return id;
}

void drawStaticOverlay()
{
  int len = 10;

  // corner brackets
  tft.drawLine(2, 2, 2 + len, 2, DIM_COLOR);
  tft.drawLine(2, 2, 2, 2 + len, DIM_COLOR);
  tft.drawLine(SCREEN_W - 2 - len, 2, SCREEN_W - 2, 2, DIM_COLOR);
  tft.drawLine(SCREEN_W - 2, 2, SCREEN_W - 2, 2 + len, DIM_COLOR);
  tft.drawLine(2, SCREEN_H - 2, 2 + len, SCREEN_H - 2, DIM_COLOR);
  tft.drawLine(2, SCREEN_H - 2 - len, 2, SCREEN_H - 2, DIM_COLOR);
  tft.drawLine(SCREEN_W - 2 - len, SCREEN_H - 2, SCREEN_W - 2, SCREEN_H - 2, DIM_COLOR);
  tft.drawLine(SCREEN_W - 2, SCREEN_H - 2 - len, SCREEN_W - 2, SCREEN_H - 2, DIM_COLOR);

  // camera label at bottom, centered
  tft.setTextColor(DIM_COLOR, BG_COLOR);
  tft.setTextSize(1);
  tft.setCursor(6, SCREEN_H - 20);
  tft.print("MILSTEIN 5F");
  tft.setCursor(6, SCREEN_H - 10);
  tft.print("CAM 03");

  // // scanlines
  // for (int y = 0; y < SCREEN_H; y += 4) {
  //   tft.drawFastHLine(0, y, SCREEN_W, 0x0020);
  // }
}

void drawRecIndicator()
{
  // REC in top-right
  tft.setTextSize(1);
  tft.setCursor(SCREEN_W - 34, 6);
  if (recVisible)
  {
    tft.setTextColor(REC_COLOR, BG_COLOR);
    tft.print("REC");
    tft.fillCircle(SCREEN_W - 8, 9, 3, REC_COLOR);
  }
  else
  {
    tft.setTextColor(BG_COLOR, BG_COLOR);
    tft.print("REC");
    tft.fillCircle(SCREEN_W - 8, 9, 3, BG_COLOR);
  }
}

void drawTimestamp(unsigned long now)
{
  unsigned long totalSec = 31620 + (now / 1000);
  int hh = (totalSec / 3600) % 24;
  int mm = (totalSec % 3600) / 60;
  int ss = totalSec % 60;
  char buf[16];
  sprintf(buf, "%02d:%02d:%02d", hh, mm, ss);
  tft.setTextSize(1);
  tft.setTextColor(DIM_COLOR, BG_COLOR);
  tft.setCursor(6, 6);
  tft.print(buf);
}

void drawCentralText(String id, bool scanning)
{
  int centerX = SCREEN_W / 2;
  int centerY = SCREEN_H / 2;

  tft.fillRect(4, 30, SCREEN_W - 8, SCREEN_H - 60, BG_COLOR);

  if (scanning)
  {
    tft.setTextColor(SCAN_COLOR, BG_COLOR);
    tft.setTextSize(1);
    tft.setCursor(centerX - 36, centerY - 4);
    tft.print("SCANNING...");
    return;
  }

  // separator lines
  tft.drawFastHLine(10, centerY - 40, SCREEN_W - 20, DIM_COLOR);
  tft.drawFastHLine(10, centerY + 20, SCREEN_W - 20, DIM_COLOR);

  // "ACCESS LOG" label
  tft.setTextSize(1);
  tft.setTextColor(DIM_COLOR, BG_COLOR);
  tft.setCursor(centerX - 30, centerY - 34);
  tft.print("ACCESS LOG");

  // student ID
  tft.setTextColor(TEXT_COLOR, BG_COLOR);
  tft.setTextSize(2);
  int idPixelWidth = id.length() * 12;
  tft.setCursor(centerX - idPixelWidth / 2, centerY - 18);
  tft.print(id);

  // "scanned onto campus"
  tft.setTextSize(1);
  tft.setTextColor(DIM_COLOR, BG_COLOR);
  String sub = "scanned onto campus";
  int subWidth = sub.length() * 6;
  tft.setCursor(centerX - subWidth / 2, centerY + 8);
  tft.print(sub);

  // philosophical footer — pushed lower
  tft.setTextColor(0x0180, BG_COLOR);
  tft.setCursor(centerX - 42, centerY + 45);
  tft.print("Was everything");
  tft.setCursor(centerX - 58, centerY + 55);
  tft.print("meant to be watched?");

  drawStaticOverlay();
  drawRecIndicator();
}

void eraseCentralText()
{
  tft.fillRect(4, 30, SCREEN_W - 8, SCREEN_H - 60, BG_COLOR);
  drawStaticOverlay();
}

void blinkTransition()
{
  for (int i = 0; i < 3; i++)
  {
    eraseCentralText();
    delay(70);
    drawCentralText(currentID, false);
    delay(70);
  }
  eraseCentralText();
  delay(100);
  drawCentralText("", true);
  delay(300);
  eraseCentralText();
  delay(80);
  for (int i = 0; i < 3; i++)
  {
    drawCentralText(nextID, false);
    delay(60);
    eraseCentralText();
    delay(60);
  }
  drawCentralText(nextID, false);
}

void triggerGlitch()
{
  if (currentID.length() == 0)
    return;
  inGlitch = true;
  glitchCharPos = random(0, currentID.length());
  glitchChar = currentID[glitchCharPos];
  char fakeChar = (glitchCharPos < 2) ? (char)('A' + random(0, 26)) : (char)('0' + random(0, 10));
  int startX = (SCREEN_W / 2) - (currentID.length() * 12 / 2);
  tft.setTextSize(2);
  tft.setTextColor(BG_COLOR, BG_COLOR);
  tft.setCursor(startX + glitchCharPos * 12, SCREEN_H / 2 - 18);
  tft.print(glitchChar);
  tft.setTextColor(TFT_WHITE, BG_COLOR);
  tft.setCursor(startX + glitchCharPos * 12, SCREEN_H / 2 - 18);
  tft.print(fakeChar);
  glitchTimer = millis() + random(60, 180);
}

void restoreGlitch()
{
  inGlitch = false;
  int startX = (SCREEN_W / 2) - (currentID.length() * 12 / 2);
  tft.setTextSize(2);
  tft.setTextColor(TEXT_COLOR, BG_COLOR);
  tft.setCursor(startX + glitchCharPos * 12, SCREEN_H / 2 - 18);
  tft.print(glitchChar);
}