#include "M5Cardputer.h"
#include <vector>
#include <string>
#include "DejaVuSans16_CP1251.h"

// Ответы Magic 8 Ball с ручным переносом строк (\n).
const char* responses[] = {
  // Положительные
  "Бесспорно",
  "Определённо\nда",
  "Без\nсомнений",
  "Да,\nопределённо",
  "Можешь\nрассчитывать\nна это",
  "Как мне\nкажется,\nда",
  "Скорее\nвсего",
  "Хорошие\nперспективы",
  "Да",
  "Всё\nуказывает\nна да",

  // Нейтральные
  "Ответ неясен,\nпопробуй\nснова",
  "Спроси\nпозже",
  "Лучше\nне говорить\nсейчас",
  "Не могу\nпредсказать\nсейчас",
  "Сосредоточься\ни спроси\nснова",

  // Отрицательные
  "Не рассчитывай\nна это",
  "Мой ответ:\nнет",
  "Мои источники\nговорят: нет",
  "Перспективы\nне очень",
  "Очень\nсомнительно"
};

constexpr int numResponses = sizeof(responses) / sizeof(responses[0]);
bool isShaking = false;

// Преобразует UTF-8 в CP1251, в которой записаны символы нашего шрифта.
std::string utf8ToCp1251(const char* text) {
  std::string result;
  const auto* bytes = reinterpret_cast<const uint8_t*>(text);

  while (*bytes != 0) {
    uint32_t codepoint = 0;

    if (*bytes < 0x80) {
      codepoint = *bytes++;
    } else if ((*bytes & 0xE0) == 0xC0 && (bytes[1] & 0xC0) == 0x80) {
      codepoint = ((bytes[0] & 0x1F) << 6) | (bytes[1] & 0x3F);
      bytes += 2;
    } else if ((*bytes & 0xF0) == 0xE0 &&
               (bytes[1] & 0xC0) == 0x80 && (bytes[2] & 0xC0) == 0x80) {
      codepoint = ((bytes[0] & 0x0F) << 12) |
                  ((bytes[1] & 0x3F) << 6) | (bytes[2] & 0x3F);
      bytes += 3;
    } else {
      ++bytes;
      continue;
    }

    if (codepoint <= 0x7F) {
      result.push_back(static_cast<char>(codepoint));
    } else if (codepoint >= 0x0410 && codepoint <= 0x044F) {
      result.push_back(static_cast<char>(codepoint - 0x0410 + 0xC0));
    } else if (codepoint == 0x0401) {  // Ё
      result.push_back(static_cast<char>(0xA8));
    } else if (codepoint == 0x0451) {  // ё
      result.push_back(static_cast<char>(0xB8));
    } else {
      result.push_back('?');
    }
  }

  return result;
}

void drawCenteredMultilineText(const char* text, int centerX, int startY, int lineHeight);

void showPrompt() {
  M5Cardputer.Display.fillScreen((uint16_t)BLACK);
  M5Cardputer.Display.setTextColor((uint16_t)WHITE);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.setTextDatum(MC_DATUM);
  drawCenteredMultilineText("Спроси меня,\nпотом встряхни!", 120, 65, 18);
}

// Делит текст на строки и центрирует весь блок и каждую строку отдельно.
void drawCenteredMultilineText(const char* text, int centerX, int startY, int lineHeight) {
  std::string str(text);
  std::vector<std::string> lines;
  size_t pos = 0;

  while ((pos = str.find('\n')) != std::string::npos) {
    lines.push_back(str.substr(0, pos));
    str.erase(0, pos + 1);
  }
  lines.push_back(str);

  int centeredStartY = startY - (static_cast<int>((lines.size() - 1) * lineHeight) / 2);
  for (size_t i = 0; i < lines.size(); i++) {
    int currentY = centeredStartY + (i * lineHeight);
    std::string cp1251Line = utf8ToCp1251(lines[i].c_str());
    M5Cardputer.Display.drawString(cp1251Line.c_str(), centerX, currentY);
  }
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg);

  // IMU уже инициализирован внутри M5Cardputer.begin(cfg).
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.powerSaveOff();
  M5Cardputer.Display.setBrightness(128);
  M5Cardputer.Display.setAttribute(lgfx::attribute::utf8_switch, false);
  M5Cardputer.Display.setFont(&DejaVuSans16CP1251);
  M5Cardputer.Display.setTextWrap(false, false);
  showPrompt();
}

void loop() {
  M5Cardputer.update();

  float ax = 0, ay = 0, az = 0;
  M5.Imu.getAccel(&ax, &ay, &az);

  float totalAccel = abs(ax) + abs(ay) + abs(az);

  if (totalAccel > 2.5 && !isShaking) {
    isShaking = true;

    // 1. Экран размышления
    M5Cardputer.Display.fillScreen((uint16_t)BLACK);
    M5Cardputer.Display.setTextColor((uint16_t)WHITE);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextDatum(MC_DATUM);
    std::string thinking = utf8ToCp1251("Думаю...");
    M5Cardputer.Display.drawString(thinking.c_str(), 120, 67);

    delay(1000);

    uint16_t customGray = M5Cardputer.Display.color565(50, 50, 50);
    uint16_t ballBlue   = M5Cardputer.Display.color565(0, 120, 255);
    uint16_t pureBlack  = (uint16_t)BLACK;

    // 2. Рисование графики
    M5Cardputer.Display.fillScreen(customGray);
    M5Cardputer.Display.fillCircle(120, 67, 120, pureBlack);
    M5Cardputer.Display.fillTriangle(25, 30, 215, 30, 115, 125, ballBlue);

    // 3. Вывод случайного ответа
    M5Cardputer.Display.setTextColor(pureBlack);
    M5Cardputer.Display.setTextSize(1);
    M5Cardputer.Display.setTextDatum(MC_DATUM);
    M5Cardputer.Display.setTextWrap(false, false);
    drawCenteredMultilineText(responses[random(numResponses)], 118, 56, 16);

    delay(5000);
    showPrompt();
    isShaking = false;
  }

  delay(20);
}
