#include "display.h"
#include "config.h"

U8G2_ST7920_128X64_F_SW_SPI lcd(U8G2_R0, LCD_CLK, LCD_DAT, LCD_CS, U8X8_PIN_NONE);

// The waits and the repeated begin() are intentional: keep them
void displayBegin() {
  delay(1000);
  lcd.begin();
  delay(200);
  lcd.begin();
  delay(100);
}

void drawCentered(int y, const char *text) {
  lcd.drawUTF8((128 - lcd.getUTF8Width(text)) / 2, y, text);
}

void drawTitleBar(const char *title, int current, int total) {
  char text[12];
  lcd.drawBox(0, 0, 128, 12);
  lcd.setDrawColor(0);
  lcd.setFont(u8g2_font_6x12_tf);
  lcd.drawUTF8(3, 10, title);
  if (total > 0) {
    snprintf(text, sizeof(text), "%d/%d", current + 1, total);
    lcd.drawUTF8(125 - lcd.getUTF8Width(text), 10, text);
  }
  lcd.setDrawColor(1);
}
