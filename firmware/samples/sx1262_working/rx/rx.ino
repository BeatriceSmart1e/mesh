#include <Arduino.h>
#include <RadioLib.h>

static const int PIN_SX1262_NSS = PA4;
static const int PIN_SX1262_DIO1 = PC15;
static const int PIN_SX1262_RST = PA3;
static const int PIN_SX1262_BUSY = PA2;

SX1262 radio = new Module(PIN_SX1262_NSS, PIN_SX1262_DIO1, PIN_SX1262_RST, PIN_SX1262_BUSY);

static volatile bool radioIrq = false;
static float currentFreqMhz = 868.1f;
static float currentBandwidthKhz = 125.0f;
static int currentSpreadingFactor = 7;
static int currentCodingRate = 5;
static int currentSyncWord = 0x34;

void setRadioIrq() {
  radioIrq = true;
}

void printConfig() {
  Serial.println("Current LoRa RX config:");
  Serial.print("  freq MHz: ");
  Serial.println(currentFreqMhz, 3);
  Serial.print("  bw kHz  : ");
  Serial.println(currentBandwidthKhz, 1);
  Serial.print("  sf      : ");
  Serial.println(currentSpreadingFactor);
  Serial.print("  cr      : 4/");
  Serial.println(currentCodingRate);
  Serial.print("  sync    : 0x");
  Serial.println(currentSyncWord, HEX);
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  help");
  Serial.println("  status");
  Serial.println("  set freq 868.1");
  Serial.println("  set sf 7");
  Serial.println("  set bw 125");
  Serial.println("  set cr 5");
  Serial.println("  set sw 34");
  Serial.println("  preset lorawan");
  Serial.println("  preset p2p");
  Serial.println("  apply");
}

int applyRadioConfig() {
  radio.clearDio1Action();
  int state = radio.begin(currentFreqMhz, currentBandwidthKhz, currentSpreadingFactor,
                          currentCodingRate, currentSyncWord, 10, 8, 1.6, false);
  if (state != RADIOLIB_ERR_NONE) {
    return state;
  }

  radio.setCRC(false);
  radioIrq = false;
  radio.setDio1Action(setRadioIrq);
  return radio.startReceive();
}

bool isPrintableAscii(const String& value) {
  if (value.length() == 0) {
    return true;
  }

  int printableCount = 0;
  for (size_t i = 0; i < value.length(); ++i) {
    char ch = value[i];
    if ((ch >= 32 && ch <= 126) || ch == '\r' || ch == '\n' || ch == '\t') {
      printableCount++;
    }
  }

  return printableCount == (int)value.length();
}

void printHexPayload(const String& value) {
  Serial.print("HEX: ");
  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t byteValue = (uint8_t)value[i];
    if (byteValue < 16) {
      Serial.print('0');
    }
    Serial.print(byteValue, HEX);
    Serial.print(' ');
  }
  Serial.println();
}

void printPacket(const String& payload) {
  Serial.print("RX ");
  Serial.print(millis());
  Serial.print(" ms RSSI=");
  Serial.print(radio.getRSSI());
  Serial.print(" dBm SNR=");
  Serial.print(radio.getSNR());
  Serial.print(" dB len=");
  Serial.println(payload.length());

  if (isPrintableAscii(payload)) {
    Serial.print("TXT: ");
    Serial.println(payload);
  } else {
    printHexPayload(payload);
  }
}

void applyPreset(const String& preset) {
  if (preset == "lorawan") {
    currentFreqMhz = 868.1f;
    currentBandwidthKhz = 125.0f;
    currentSpreadingFactor = 7;
    currentCodingRate = 5;
    currentSyncWord = 0x34;
  } else if (preset == "p2p") {
    currentFreqMhz = 868.0f;
    currentBandwidthKhz = 125.0f;
    currentSpreadingFactor = 7;
    currentCodingRate = 5;
    currentSyncWord = 0x12;
  }
}

void handleCommand(String input) {
  input.trim();
  if (input.length() == 0) {
    return;
  }

  if (input == "help") {
    printHelp();
    return;
  }

  if (input == "status") {
    printConfig();
    return;
  }

  if (input == "preset lorawan") {
    applyPreset("lorawan");
    printConfig();
    Serial.println("Run 'apply' to restart receiver with this preset.");
    return;
  }

  if (input == "preset p2p") {
    applyPreset("p2p");
    printConfig();
    Serial.println("Run 'apply' to restart receiver with this preset.");
    return;
  }

  if (input == "apply") {
    int state = applyRadioConfig();
    if (state == RADIOLIB_ERR_NONE) {
      Serial.println("Receive mode active.");
      printConfig();
    } else {
      Serial.print("apply failed: ");
      Serial.println(state);
    }
    return;
  }

  if (input.startsWith("set freq ")) {
    currentFreqMhz = input.substring(9).toFloat();
    Serial.println("Frequency updated. Run 'apply'.");
    return;
  }

  if (input.startsWith("set sf ")) {
    currentSpreadingFactor = input.substring(7).toInt();
    Serial.println("Spreading factor updated. Run 'apply'.");
    return;
  }

  if (input.startsWith("set bw ")) {
    currentBandwidthKhz = input.substring(7).toFloat();
    Serial.println("Bandwidth updated. Run 'apply'.");
    return;
  }

  if (input.startsWith("set cr ")) {
    currentCodingRate = input.substring(7).toInt();
    Serial.println("Coding rate updated. Run 'apply'.");
    return;
  }

  if (input.startsWith("set sw ")) {
    currentSyncWord = (int)strtol(input.substring(7).c_str(), nullptr, 16);
    Serial.println("Sync word updated. Run 'apply'.");
    return;
  }

  Serial.println("Unknown command. Type 'help'.");
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("DX-PJ26 + DX-LR30 receive tool");
  Serial.println("Passive LoRa RX for common EU 868 MHz settings.");

  int state = applyRadioConfig();
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println("SX1262 init OK");
    Serial.println("Receive mode active.");
    printConfig();
    printHelp();
  } else {
    Serial.print("SX1262 init failed: ");
    Serial.println(state);
  }
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    handleCommand(input);
  }

  if (radioIrq) {
    radioIrq = false;

    String payload;
    int state = radio.readData(payload);
    if (state == RADIOLIB_ERR_NONE) {
      printPacket(payload);
    } else if (state != RADIOLIB_ERR_CRC_MISMATCH) {
      Serial.print("RX error: ");
      Serial.println(state);
    }

    radio.startReceive();
  }

  static unsigned long lastTick = 0;
  if (millis() - lastTick >= 5000) {
    lastTick = millis();
    Serial.println("listening");
  }
}
