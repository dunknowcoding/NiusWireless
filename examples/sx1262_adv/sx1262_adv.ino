/*
 * sx1262_adv — SX1262 LoRa advanced example
 *
 * This example assumes a 3.3 V direct-SPI SX1262 board with a crystal
 * and a DIO2-controlled RF switch. Check the exact module schematic first.
 * UART modems and boards requiring separate RXEN/TXEN need different code.
 * Use the board's default hardware SPI bus, a supply rated for TX current,
 * compatible logic levels, common ground and a suitable antenna.
 * The GPIO numbers below are host choices, not module pad numbers.
 * See docs/SX1262.md before connecting hardware.
 */

#include <NiusWireless.h>

#define SX1262_CS_PIN    10
#define SX1262_RST_PIN    9
#define SX1262_BUSY_PIN   8
#define SX1262_DIO1_PIN   2

NiusSX1262 radio(SX1262_CS_PIN, SX1262_RST_PIN, SX1262_BUSY_PIN, SX1262_DIO1_PIN);

volatile bool irqFired = false;

void onDIO1() {
    irqFired = true;
}

void setup() {
    Serial.begin(9600);
    delay(1500);

    Serial.println("NiusWireless - SX1262 Advanced Example");
    Serial.println("---------------------------------------");

    if (!radio.begin(915.0)) {
        Serial.println("ERROR: SX1262 not found.");
        while (1) { delay(500); }
    }

    // This example assumes the RF switch is wired to DIO2.
    radio.setDIO2AsRFSwitch(true);

    // Custom LoRa parameters for longer range
    radio.setBandwidth(125000);    // 125 kHz
    radio.setSpreadingFactor(10);  // SF10 — good range, moderate throughput
    radio.setCodingRate(5);        // 4/5
    radio.setTxPower(22);          // Maximum 22 dBm (SX1262 / SX1268)
    radio.setPreambleLength(8);
    radio.setSyncWord(0x12);       // Private network
    radio.enableCRC();

    Serial.print("Version: ");
    Serial.println(radio.getVersion());
    Serial.println("Config: 915 MHz, BW125, SF10, CR4/5, 22 dBm");

    // Attach interrupt on DIO1
    attachInterrupt(digitalPinToInterrupt(SX1262_DIO1_PIN), onDIO1, RISING);

    radio.startReceive();
    Serial.println("Listening...");
    Serial.println();
}

void loop() {
    // ---- TX every 6 s -----------------------------------------------
    static unsigned long lastTx = 0;
    if (millis() - lastTx >= 6000) {
        // CAD before transmitting
        if (radio.isChannelActive()) {
            Serial.println("Channel busy — skipping TX.");
        } else {
            radio.beginPacket();
            radio.writeStr("Hello from SX1262 ADV");
            Serial.println(radio.endPacket(false) == NIUS_LORA_OK ? "TX done." : "TX timed out.");
        }
        radio.startReceive();
        lastTx = millis();
    }

    // ---- IRQ-driven RX ----------------------------------------------
    if (irqFired) {
        irqFired = false;
        // parsePacket consumes RxDone. A separate handleDIO1 would clear it first.

        uint8_t pktLen = radio.parsePacket();
        if (pktLen > 0) {
            Serial.print("RX (");
            Serial.print(pktLen);
            Serial.print(" B): ");
            uint8_t buf[128];
            uint8_t n = radio.readBuf(buf, sizeof(buf) - 1);
            buf[n] = 0;
            Serial.println((char *)buf);
            Serial.print("  RSSI=");
            Serial.print(radio.getRSSI());
            Serial.print(" dBm  SNR=");
            Serial.print(radio.getSNR());
            Serial.println(" dB");
        }
    }

    // ---- Print ambient RSSI every 10 s ------------------------------
    static unsigned long lastRssi = 0;
    if (millis() - lastRssi >= 10000) {
        Serial.print("Ambient RSSI: ");
        Serial.print(radio.getLastRSSI());
        Serial.println(" dBm");
        lastRssi = millis();
    }
}
