const int ledExterno = GPIO_NUM_23;

// ------------------------------

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "DHT.h"
#include <Adafruit_Sensor.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// ------------------------------
// DISPLAY
// ------------------------------
void displayInit() {
  display.begin(0x3C, true);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println("Sistema listo");
  display.display();
}

void mostrarModo1() {
  display.clearDisplay();
  display.setCursor(0, 0);

  display.println("Modo 1");
  display.print("Pote: ");
  display.println(estadoPote);

  display.print("LED: ");
  display.println(estadoPote);

  display.display();
}

void mostrarModo2(float humedad, float temperatura, unsigned long segundos) {
  display.clearDisplay();
  display.setCursor(0, 0);

  display.println("Modo 2");
  display.print("Hum: ");
  display.print(humedad);
  display.println("%");

  display.print("Temp: ");
  display.print(temperatura);
  display.println(" C");

  display.print("Tiempo: ");
  display.print(segundos);
  display.println(" s");

  display.display();
}

void mostrarModo3() {
  display.clearDisplay();
  display.setCursor(0, 0);

  display.println("Modo 3: MAX");

  display.print("M: ");
  display.println(M);

  display.print("Porc: ");
  display.print((M * 100) / 4095);
  display.println("%");

  display.display();
}

void mostrarModo4() {
  display.clearDisplay();
  display.setCursor(0, 0);

  display.println("Modo 4: MIN");

  display.print("m: ");
  display.println(m);

  display.print("Porc: ");
  display.print((m * 100) / 4095);
  display.println("%");

  display.display();
}

// ------------------------------
// BOTÓN MODO
// ------------------------------
const int pinBoton = GPIO_NUM_19;

int ultimoEstadoBoton = HIGH;
int estadoBoton = HIGH;
int modo = 1;

unsigned long ultimoRebote = 0;
unsigned long delayRebote = 200;

// ------------------------------
// POTENCIÓMETRO
// ------------------------------
const int potePin = 32;
int estadoPote;

// ------------------------------
// DHT
// ------------------------------
#define DHTPIN 33
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// ------------------------------
// TOUCH
// ------------------------------
const int touchMas = T0;
const int touchMenos = T5;

int M = 4095;
int m = 0;

volatile bool touchDetectado1 = false;
volatile bool touchDetectado2 = false;

void IRAM_ATTR handleTouch1() {
  touchDetectado1 = true;
}

void IRAM_ATTR handleTouch2() {
  touchDetectado2 = true;
}

// ------------------------------
// ALARMA
// ------------------------------
void actualizarAlarma() {
  estadoPote = analogRead(potePin);

  if (estadoPote > M || estadoPote < m) {
    digitalWrite(ledExterno, HIGH);
  } else {
    digitalWrite(ledExterno, LOW);
  }
}

// ------------------------------
// SETUP
// ------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(pinBoton, INPUT_PULLUP);
  pinMode(potePin, INPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(ledExterno, OUTPUT);

  analogWriteResolution(LED_BUILTIN, 12);
  analogReadResolution(12);

  dht.begin();

  touchAttachInterrupt(touchMas, handleTouch1, 400);
  touchAttachInterrupt(touchMenos, handleTouch2, 400);

  displayInit();

  Serial.println("Sistema iniciado");
  Serial.print("Modo actual: ");
  Serial.println(modo);
}

// ------------------------------
// LOOP
// ------------------------------
void loop() {
  leerBoton();

  if (modo == 1) {
    modo1();
  }

  if (modo == 2) {
    modo2();
  }

  if (modo == 3) {
    modo3();
  }

  if (modo == 4) {
    modo4();
  }
}

// ------------------------------
// FUNCIÓN DEL BOTÓN
// ------------------------------
void leerBoton() {
  int lectura = digitalRead(pinBoton);

  if (lectura != ultimoEstadoBoton) {
    ultimoRebote = millis();
  }

  if ((millis() - ultimoRebote) > delayRebote) {
    if (lectura != estadoBoton) {
      estadoBoton = lectura;

      if (estadoBoton == LOW) {
        modo = modo + 1;

        if (modo > 4) {
          modo = 1;
        }

        Serial.print("Modo actual: ");
        Serial.println(modo);
      }
    }
  }

  ultimoEstadoBoton = lectura;
}

// ------------------------------
// MODO 1
// ------------------------------
void modo1() {
  estadoPote = analogRead(potePin);

  analogWrite(LED_BUILTIN, estadoPote);

  actualizarAlarma();

  Serial.print("Modo 1 | Pote: ");
  Serial.print(estadoPote);
  Serial.print(" | LED: ");
  Serial.print(estadoPote);
  Serial.print(" | Min: ");
  Serial.print(m);
  Serial.print(" | Max: ");
  Serial.println(M);

  mostrarModo1();

  delay(50);
}

// ------------------------------
// MODO 2
// ------------------------------
void modo2() {
  delay(50);

  float humedad = dht.readHumidity();
  float temperatura = dht.readTemperature();

  if (isnan(humedad) || isnan(temperatura)) {
    Serial.println("Error al leer el sensor DHT");
    return;
  }

  unsigned long segundos = millis() / 1000;

  Serial.print("Modo 2 | Humedad: ");
  Serial.print(humedad);
  Serial.print("% | Temp: ");
  Serial.print(temperatura);
  Serial.print("°C | Tiempo: ");
  Serial.print(segundos);
  Serial.println(" s");

  mostrarModo2(humedad, temperatura, segundos);
}

// ------------------------------
// MODO 3
// ------------------------------
void modo3() {
  bool cambio = false;

  if (touchDetectado1) {
    M += 50;
    touchDetectado1 = false;
    if (M > 4095) M = 4095;
    cambio = true;
  }

  if (touchDetectado2) {
    M -= 50;
    touchDetectado2 = false;
    if (M < m) M = m;
    cambio = true;
  }

  if (cambio) {
    actualizarAlarma();
    mostrarModo3();
  }

  delay(50);
}

// ------------------------------
// MODO 4
// ------------------------------
void modo4() {
  bool cambio = false;

  if (touchDetectado1) {
    m += 50;
    touchDetectado1 = false;
    if (m > M) m = M;
    cambio = true;
  }

  if (touchDetectado2) {
    m -= 50;
    touchDetectado2 = false;
    if (m < 0) m = 0;
    cambio = true;
  }

  if (cambio) {
    actualizarAlarma();
    mostrarModo4();
  }

  delay(50);
}