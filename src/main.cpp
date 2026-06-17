#include "M5Cardputer.h"
#include <vector>
#include <string>

// Lista odpowiedzi Magic 8 Ball z ręcznym łamaniem linii (\n)
const char* responses[] = {
  // Affirmative
  "It is\ncertain", 
  "It is\ndecidedly\nso", 
  "Without\na doubt", 
  "Yes,\ndefinitely", 
  "You may\nrely on it", 
  "As I\nsee it,\nyes", 
  "Most\nlikely", 
  "Outlook\ngood", 
  "Yes", 
  "Signs\npoint to\nyes", 
  
  // Neutral
  "Reply hazy,\ntry again", 
  "Ask again\nlater", 
  "Better not\ntell you\nnow", 
  "Cannot\npredict\nnow", 
  "Concentrate\nand ask\nagain", 
  
  // Negative
  "Don't\ncount\non it", 
  "My reply\nis no", 
  "My sources\nsay no", 
  "Outlook\nnot so\ngood", 
  "Very\ndoubtful"
};

const int numResponses = 20;
bool isShaking = false;

void showPrompt() {
  M5Cardputer.Display.fillScreen((uint16_t)BLACK);
  M5Cardputer.Display.setTextColor((uint16_t)WHITE);
  M5Cardputer.Display.setTextSize(2);
  M5Cardputer.Display.setTextDatum(MC_DATUM); 
  M5Cardputer.Display.drawString("Ask me,\nthen shake!", 120, 67);
}

// Pomocnicza funkcja, która dzieli tekst na linijki i każdą z nich centruje osobno
void drawCenteredMultilineText(const char* text, int centerX, int startY, int lineHeight) {
  std::string str(text);
  std::vector<std::string> lines;
  size_t pos = 0;
  
  // Dzielenie ciągu tekstowego na wektor pojedynczych linii w miejscach '\n'
  while ((pos = str.find('\n')) != std::string::npos) {
    lines.push_back(str.substr(0, pos));
    str.erase(0, pos + 1);
  }
  lines.push_back(str); // Dodanie ostatniej linii

  // Rysowanie każdej linii z osobnym centrowaniem (MC_DATUM) przesuniętej w pionie
  for (size_t i = 0; i < lines.size(); i++) {
    int currentY = startY + (i * lineHeight);
    M5Cardputer.Display.drawString(lines[i].c_str(), centerX, currentY);
  }
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg);
  
  M5.Imu.begin();
  M5Cardputer.Display.setRotation(1);
  showPrompt();
}

void loop() {
  M5Cardputer.update();

  float ax = 0, ay = 0, az = 0;
  M5.Imu.getAccel(&ax, &ay, &az);
  
  float totalAccel = abs(ax) + abs(ay) + abs(az);

  if (totalAccel > 2.5 && !isShaking) {
    isShaking = true;
    
    // 1. Ekran myślenia
    M5Cardputer.Display.fillScreen((uint16_t)BLACK);
    M5Cardputer.Display.setTextColor((uint16_t)WHITE);
    M5Cardputer.Display.setTextSize(2);
    M5Cardputer.Display.setTextDatum(MC_DATUM);
    M5Cardputer.Display.drawString("Thinking...", 120, 67);
    
    delay(1000); 
    
    uint16_t customGray = M5Cardputer.Display.color565(50, 50, 50); 
    uint16_t ballBlue   = M5Cardputer.Display.color565(0, 120, 255);
    uint16_t pureBlack  = (uint16_t)BLACK;
    
    // 2. Rysowanie grafiki
    M5Cardputer.Display.fillScreen(customGray); 
    M5Cardputer.Display.fillCircle(120, 67, 120, pureBlack); 
    M5Cardputer.Display.fillTriangle(25, 30, 215, 30, 115, 125, ballBlue);

    // 3. Konfiguracja wyświetlania tekstu
    M5Cardputer.Display.setTextColor(pureBlack); 
    M5Cardputer.Display.setTextSize(2);          
    M5Cardputer.Display.setTextDatum(MC_DATUM);  // Kluczowe: drawString będzie centrować każdy wiersz
    M5Cardputer.Display.setTextWrap(false, false);
    
    // Wywołanie naszej nowej funkcji:
    // Parametry: (tekst, środek_X, początkowy_Y, wysokość_linii_w_pikselach)
    // Dla czcionki rozmiaru 2, odstęp między liniami 18-20 pikseli wygląda bardzo zgrabnie.
    drawCenteredMultilineText(responses[random(numResponses)], 118, 50, 18);
    
    delay(5000); 
    showPrompt();
    isShaking = false;
  }
  
  delay(20); 
}