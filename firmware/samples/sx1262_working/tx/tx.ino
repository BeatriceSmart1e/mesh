#include <Arduino.h>
#include <RadioLib.h>

static const int PIN_SX1262_NSS = PA4;
static const int PIN_SX1262_DIO1 = PC15;
static const int PIN_SX1262_RST = PA3;
static const int PIN_SX1262_BUSY = PA2;

SX1262 radio = new Module(PIN_SX1262_NSS, PIN_SX1262_DIO1, PIN_SX1262_RST, PIN_SX1262_BUSY);

static unsigned long lastSend = 0;
static unsigned int sequenceNumber = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("DX-PJ26 + DX-LR30 transmitter");

  int state = radio.begin(868.1, 125.0, 7, 5, 0x34, 10, 8, 1.6, false);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print("SX1262 init failed: ");
    Serial.println(state);
    while (true) {
      delay(1000);
    }
  }

  radio.setCRC(false);
  Serial.println("TX ready on 868.1 MHz, SF7, BW125, CR 4/5, SW 0x34");
}

void loop() {
  if (millis() - lastSend < 3000) {
    return;
  }

  lastSend = millis();
  String payload = "hi, how are you? seq=" + String(sequenceNumber++);

  int state = radio.transmit(payload);
  if (state == RADIOLIB_ERR_NONE) {
    Serial.print("TX OK: ");
    Serial.println(payload);
  } else {
    Serial.print("TX error: ");
    Serial.println(state);
  }
}
