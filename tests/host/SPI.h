#pragma once
#include <vector>
#include <cstdint>
enum { MSBFIRST, SPI_MODE0 };
struct SPISettings { SPISettings(uint32_t, int, int) {} };
using Bytes = std::vector<uint8_t>;
struct FakeSPI {
    Bytes sent;
    Bytes irq = {0, 0x24, 0, 2};
    void begin() {}
    void beginTransaction(SPISettings) { sent.clear(); }
    void endTransaction() {}
    uint8_t transfer(uint8_t byte) {
        const size_t offset = sent.size();
        sent.push_back(byte);
        // First byte clocks the opcode. Status precedes data except for GetStatus.
        Bytes reply;
        switch (sent[0]) {
            case 0xc0: reply = {0, 0x24}; break;
            case 0x12: reply = irq; break;
            case 0x13: reply = {0, 0x24, 2, 7}; break;
            case 0x1e: reply = {0, 0, 0x24, 0x41, 0x42}; break;
            case 0x14: reply = {0, 0x24, 140, 0xf8, 144}; break;
            case 0x15: reply = {0, 0x24, 180}; break;
            case 0x1d: reply = {0, 0, 0, 0x24, 0x14, 0x24}; break;
        }
        return offset < reply.size() ? reply[offset] : 0;
    }
};
extern FakeSPI SPI;
