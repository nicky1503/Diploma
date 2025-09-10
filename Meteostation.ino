#include <SPI.h>    // Библиотека за SPI комуникация
#include <RF24.h>   // Библиотека за работа с nRF24L01+ радиомодул
#include <DHT.h>    // Библиотека за работа със сензора DHT22

// Дефиниране на пиновете
#define CE_PIN 7
#define CSN_PIN 8
#define DHTPIN 3
#define DHTTYPE DHT22
#define MQ135_A A0   // Аналогов изход на MQ135
#define MQ135_D 2    // Дигитален изход на MQ135

// Инициализация на радиото и сензора
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001";   // Адрес за комуникация
DHT dht(DHTPIN, DHTTYPE);

// Структура за съхраняване на измерените данни
struct SensorData {
  float temperature;     // Температура (°C)
  float humidity;        // Влажност (%)
  int gasLevelAnalog;    // Аналогово ниво от MQ135
  bool airBad;           // Булев индикатор – дали въздухът е „лош“
};

void setup() {
  Serial.begin(9600);    // Стартиране на серийна комуникация
  dht.begin();           // Стартиране на DHT22
  pinMode(MQ135_D, INPUT); // Задаване на дигиталния изход на MQ135 като вход

  // Настройка на радиомодула
  radio.begin();             
  radio.setPALevel(RF24_PA_LOW);    // Ниско ниво на мощност (по-малко консумация)
  radio.setAutoAck(true);           // Автоматично потвърждение на пакети
  radio.setRetries(0, 0);           // Без допълнителни опити на библиотечно ниво
  radio.openWritingPipe(address);   // Задаване на адреса за предаване
  radio.stopListening();            // Модулът работи в режим „предаване“

  Serial.println("Outdoor transmitter ready."); // Индикация за готовност
}

void loop() {
  // Събиране на данни от сензорите
  SensorData data;
  data.temperature = dht.readTemperature();       // Четене на температура
  data.humidity = dht.readHumidity();             // Четене на влажност
  data.gasLevelAnalog = analogRead(MQ135_A);      // Аналогово измерване от MQ135
  data.airBad = (digitalRead(MQ135_D) == LOW);    // Проверка на дигиталния сигнал

  bool ok = false;  // Флаг за успешно предаване

  // Опит за изпращане на пакета (до 10 пъти)
  for (int attempt = 0; attempt < 10; attempt++) {
    if (radio.write(&data, sizeof(data))) { // Изпращане на структурата
      ok = true;
      break; // Успешно предаване
    }
    delay(50);  // Изчакване преди нов опит
  }

  // Индикация в серийния монитор
  Serial.println(ok ? "Sent" : "Send failed");

  delay(10000); // Пауза 10 секунди между измерванията
}
