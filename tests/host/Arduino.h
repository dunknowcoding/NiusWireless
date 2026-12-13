#pragma once
#include <cstdint>
#include <string>
using String = std::string;
enum { LOW, HIGH, INPUT, OUTPUT };
extern uint32_t nowMs;
inline uint32_t millis() { return nowMs++; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return LOW; }
inline void delay(int) {}
inline void delayMicroseconds(int) {}
