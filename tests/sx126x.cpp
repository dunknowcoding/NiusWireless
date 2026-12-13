// c++ -std=c++11 -Wall -Wextra -Itests/host tests/sx126x.cpp src/modules/LoRa/NiusLoRaSX126x.cpp -o /tmp/sx && /tmp/sx
#include "../src/modules/LoRa/NiusLoRaSX126x.h"
#include <cassert>

FakeSPI SPI;
uint32_t nowMs;
int main() {
    NiusSX1262 radio(10, 9, 8, 2);
    assert(radio.begin(915.0f));
    assert(radio.isReady() && SPI.sent == Bytes({0xc0, 0}));
    radio.setSyncWord(0x12);
    assert(SPI.sent == Bytes({0x0d, 7, 0x40, 0x14, 0x24}));
    radio.setSyncWord(0x34);
    assert(SPI.sent == Bytes({0x0d, 7, 0x40, 0x34, 0x44}));
    const uint32_t hz[] = {7800,10400,15600,20800,31250,41700,62500,125000,250000,500000};
    const uint8_t codes[] = {0,8,1,9,2,10,3,4,5,6};
    for (unsigned i = 0; i < sizeof(codes); ++i) {
        radio.setBandwidth(hz[i]);
        assert(SPI.sent == Bytes({0x8b, 7, codes[i], 1, uint8_t(i == 0)}));
    }
    radio.setSpreadingFactor(11);
    radio.setBandwidth(125000);
    assert(SPI.sent == Bytes({0x8b, 11, 4, 1, 1}));
    assert(radio.setTCXO(1.8f, 5) == NIUS_LORA_OK);
    assert(SPI.sent == Bytes({0x97, 2, 0, 1, 0x40}));
    assert(radio.setTCXO(1.8f, 262144) == NIUS_LORA_ERR_PARAM);
    assert(radio.parsePacket() == 2);
    assert(radio.readByte() == 'A' && radio.readByte() == 'B' && radio.readByte() == -1);
    assert(radio.getRSSI() == -70 && radio.getSNR() == -2);
    assert(radio.getLastRSSI() == -90);
    SPI.irq = {0, 0x24, 0, 0x42};
    assert(!radio.parsePacket() && radio.lastError == NIUS_LORA_ERR_CRC);
    SPI.irq = {0, 0x24, 1, 0x80};
    assert(radio.isChannelActive());
    SPI.irq = {0, 0x24, 0, 1};
    assert(radio.isTxDone());
    radio.beginPacket();
    radio.write('x');
    nowMs = UINT32_MAX - 100;
    assert(radio.endPacket() == NIUS_LORA_OK);
    SPI.irq = {0, 0x24, 0, 0};
    nowMs = UINT32_MAX - 100;
    assert(radio.endPacket() == NIUS_LORA_ERR_TIMEOUT);
    assert(nowMs < 3000);
}
