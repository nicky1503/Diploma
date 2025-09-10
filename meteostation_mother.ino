#include <RF24.h>       // Библиотека за работа с nRF24L01+ (радио на 2.4 GHz)
#include <DHT.h>        // Библиотека за сензора DHT (температура и влажност)
#include <Wire.h>       // I2C шина (за OLED дисплея)
#include <U8g2lib.h>    // Библиотека за управление на OLED (U8g2)

// Пинове на Arduino за периферията
#define CE_PIN    7      // CE (Chip Enable) за nRF24L01+
#define CSN_PIN   8      // CSN (Chip Select Not) за nRF24L01+
#define DHTPIN    3      // Данни от вътрешния DHT22
#define DHTTYPE   DHT22  // Типът на DHT сензора
#define MQ135_A   A0     // Аналогов изход от MQ-135 (вътрешен)
#define MQ135_D   2      // Дигитален изход от MQ-135 (вътрешен)

// Обекти за радио, адрес на тръбата, DHT и OLED
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001"; // Адрес на радиовръзката (тръба №0)
DHT dht(DHTPIN, DHTTYPE);
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE); // SH1106 128x64, I2C

// Структура на пакета, който се приема от външния модул
struct SensorData {
  float temperature;     // Външна температура (°C)
  float humidity;        // Външна влажност (%RH)
  int gasLevelAnalog;  // Външен газов показател (аналогова стойност)
  bool airBad;          // Външен булев индикатор за „лош въздух“
};

// Глобални променливи за последно приети външни данни и вътрешни измервания
SensorData outdoorData;
bool       outdoorReceived = false;

unsigned long packetCount = 0; // Брояч на приети пакети (диагностика)
float t_in      = 0;   // Вътрешна температура
float h_in      = 0;   // Вътрешна влажност
int gas_in    = 0;   // Вътрешен газов показател (аналог)
bool air_in    = false; // Вътрешен индикатор за „лош въздух“

void setup() {
  Serial.begin(9600);
  // Заглавен ред за CSV изход (за по-лесен импорт в електронни таблици)
  Serial.println("Out_T,Out_H,Out_G,Out_A,In_T,In_H,In_G,In_A");

  dht.begin();                    // Старт на вътрешния DHT22
  pinMode(MQ135_D, INPUT);        // Дигитален изход от MQ-135 като вход

  // Инициализация на nRF24L01+
  pinMode(CSN_PIN, OUTPUT);       // CSN като изход (за всеки случай)
  digitalWrite(CSN_PIN, LOW);     // Начално състояние
  radio.begin();                  // Старт на радиото
  radio.setPALevel(RF24_PA_LOW);  // Ниско ниво на мощност (достатъчно за къси разстояния)
  radio.setAutoAck(true);         // Автоматично потвърждение на пакети (ACK)
  radio.setRetries(0, 0);         // Без допълнителни повторения на библиотечно ниво
  radio.openReadingPipe(0, address); // Отваря поток 0 за четене на дадения адрес
  radio.startListening();         // Радиото в режим приемане (RX)

  // Инициализация на OLED дисплея
  oled.begin();
  oled.setFont(u8g2_font_6x12_tf); // Четлив шрифт 6x12
  oled.clearBuffer();
  oled.drawStr(0,10,"Indoor Station Ready"); // Начално съобщение
  oled.sendBuffer();
}

// Обновяване съдържанието на OLED с последните външни и вътрешни данни
void updateDisplay() {
  char buf[32];
  oled.clearBuffer();

  // Външни данни (OUT)
  oled.setCursor(0,10);
  oled.print("OUT:");
  oled.setCursor(0,20);
  sprintf(buf, "T:%2.1fC H:%2.1f%%", outdoorData.temperature, outdoorData.humidity);
  oled.print(buf);
  oled.setCursor(0,30);
  sprintf(buf, "G:%4d A:%s", outdoorData.gasLevelAnalog, outdoorData.airBad ? "BAD" : "OK");
  oled.print(buf);

  // Вътрешни данни (IN)
  oled.setCursor(0,45);
  oled.print("IN:");
  oled.setCursor(0,55);
  sprintf(buf, "T:%2.1fC H:%2.1f%%", t_in, h_in);
  oled.print(buf);
  oled.setCursor(0,65);
  sprintf(buf, "G:%4d A:%s", gas_in, air_in ? "BAD" : "OK");
  oled.print(buf);

  oled.sendBuffer(); // Изпраща буфера към дисплея
}

void loop() {
  // Приемане на пакети от външния модул, когато са налични
  if (radio.available()) {
    radio.read(&outdoorData, sizeof(outdoorData)); // Чете целия пакет в структурата
    packetCount++;            // Увеличава брояча на приети пакети
    outdoorReceived = true;   // Отбелязва, че имаме нови данни
    updateDisplay();          // Обновява OLED дисплея с външните данни
  }

  // На всеки 10 секунди: локално вътрешно измерване и един ред CSV изход
  static unsigned long lastRead = 0;
  if (millis() - lastRead >= 10000) {
    lastRead = millis();

    // Вътрешни измервания (DHT + MQ-135)
    t_in = dht.readTemperature();           // Температура вътре
    h_in = dht.readHumidity();              // Влажност вътре
    gas_in = analogRead(MQ135_A);             // Аналогов газов показател
    air_in = (digitalRead(MQ135_D) == LOW);   // Индикация за „лош въздух“ (булево)

    // Обновяване на OLED с новите вътрешни стойности
    updateDisplay();

    // Извеждане на един CSV ред: Out_T,Out_H,Out_G,Out_A,In_T,In_H,In_G,In_A
    Serial.print(outdoorData.temperature, 1); Serial.print(',');
    Serial.print(outdoorData.humidity, 1); Serial.print(',');
    Serial.print(outdoorData.gasLevelAnalog); Serial.print(',');
    Serial.print(outdoorData.airBad ? 1 : 0); Serial.print(',');
    Serial.print(t_in, 1); Serial.print(',');
    Serial.print(h_in, 1); Serial.print(',');
    Serial.print(gas_in); Serial.print(',');
    Serial.println(air_in ? 1 : 0);
  }
}