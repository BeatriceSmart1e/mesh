#include <Arduino.h>
#include <RadioLib.h>

static const int PIN_SX1262_NSS = PA4;
static const int PIN_SX1262_DIO1 = PC15;
static const int PIN_SX1262_RST = PA3;
static const int PIN_SX1262_BUSY = PA2;

SX1262 radio = new Module(PIN_SX1262_NSS, PIN_SX1262_DIO1, PIN_SX1262_RST, PIN_SX1262_BUSY);

static volatile bool radioIrq = false;

struct LoRaPacket {
  uint8_t senderID;
  uint8_t targetID;
  uint8_t messageID;
  uint8_t hopCount;
  uint8_t maxHops;
  uint8_t lastRepeater;
  char payload[64];
};

void setRadioIrq() {
  radioIrq = true;
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("========================================");
  Serial.println("DX-PJ26 + DX-LR30 Receiver Test");
  Serial.println("Based on working sx1262_working pattern");
  Serial.println("========================================");

  Serial.print("NSS: PA"); Serial.println(PIN_SX1262_NSS);
  Serial.print("DIO1: PC"); Serial.println(PIN_SX1262_DIO1);
  Serial.print("RST: PA"); Serial.println(PIN_SX1262_RST);
  Serial.print("BUSY: PA"); Serial.println(PIN_SX1262_BUSY);
  Serial.println("========================================");

  int state = radio.begin(868.0, 125.0, 7, 5, 0x12, 10, 8, 1.6, false);

  if (state != RADIOLIB_ERR_NONE) {
    Serial.print("SX1262 init failed: ");
    Serial.println(state);
    while (true) {
      delay(1000);
    }
  }

  radio.setCRC(false);
  radioIrq = false;
  radio.setDio1Action(setRadioIrq);
  state = radio.startReceive();

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println("SX1262 initialization success!");
    Serial.println("RX ready on 868.0 MHz, SF7, BW125, CR 4/5, SW 0x12");
    Serial.println("Listening for packets...");
  } else {
    Serial.print("Start receive failed: ");
    Serial.println(state);
  }
}

void loop() {
  if (radioIrq) {
    radioIrq = false;

    if (radio.getPacketLength() != sizeof(LoRaPacket)) {
      Serial.println("RX error: Unexpected packet length.");
      radio.startReceive();
      return;
    }

    LoRaPacket packet{};
    int state = radio.readData((uint8_t*)&packet, sizeof(LoRaPacket));

    if (state == RADIOLIB_ERR_NONE) {
      Serial.print("RX ");
      Serial.print(millis());
      Serial.print(" ms RSSI=");
      Serial.print(radio.getRSSI());
      Serial.print(" dBm SNR=");
      Serial.print(radio.getSNR());
      Serial.print(" dB len=");
      Serial.println(sizeof(LoRaPacket));
      Serial.println("------ RX PACKET ------");
      Serial.print("From: ");
      Serial.println(packet.senderID);
      Serial.print("To: ");
      Serial.println(packet.targetID);
      Serial.print("MsgID: ");
      Serial.println(packet.messageID);
      Serial.print("Hop: ");
      Serial.println(packet.hopCount);
      Serial.print("MaxHop: ");
      Serial.println(packet.maxHops);
      Serial.print("Via: ");
      Serial.println(packet.lastRepeater);
      Serial.print("Payload: ");
      Serial.write((const uint8_t*)packet.payload, strnlen(packet.payload, sizeof(packet.payload)));
      Serial.println();
      Serial.println("-----------------------");
    } else if (state != RADIOLIB_ERR_CRC_MISMATCH) {
      Serial.print("RX error: ");
      Serial.println(state);
    }

    radio.startReceive();
  }

  static unsigned long lastTick = 0;
  if (millis() - lastTick >= 5000) {
    lastTick = millis();
    Serial.println("listening...");
  }
}
