#include "NiusHC12.h"

#include <stdio.h>
#include <string.h>

bool NiusHC12::begin() {
    pinMode(_setPin, OUTPUT);
    digitalWrite(_setPin, HIGH);
    _beginSerial(_serialObject, _baudRate);
    _atMode = false;
    _ready = false;
    char response[24];
    _ready = command("AT", response, sizeof(response), 300) && responseOk(response);
    return _ready;
}

bool NiusHC12::isReady() { return _ready && !_atMode; }

void NiusHC12::reset() {
    char response[32];
    if (command("AT+DEFAULT", response, sizeof(response), 700) && responseOk(response)) {
        _baudRate = 9600;
        _endSerial(_serialObject);
        _beginSerial(_serialObject, _baudRate);
        _ready = true;
    }
}

String NiusHC12::getVersion() {
    char response[48];
    if (!command("AT+V", response, sizeof(response), 500)) return String("HC-12");
    return String(response);
}

size_t NiusHC12::write(const uint8_t *data, size_t length) {
    if (!isReady() || (data == NULL && length != 0)) return 0;
    return _serial->write(data, length);
}

size_t NiusHC12::read(uint8_t *destination, size_t capacity, uint32_t timeoutMs) {
    if (!isReady() || (destination == NULL && capacity != 0) || capacity == 0) return 0;
    const uint32_t start = millis();
    size_t received = 0;
    while (received < capacity) {
        while (_serial->available() > 0 && received < capacity) {
            const int value = _serial->read();
            if (value >= 0) destination[received++] = static_cast<uint8_t>(value);
        }
        if (received != 0 || timeoutMs == 0 ||
            static_cast<uint32_t>(millis() - start) >= timeoutMs) break;
        delay(1);
    }
    return received;
}

void NiusHC12::send(String data) {
    write(reinterpret_cast<const uint8_t *>(data.c_str()), data.length());
}

void NiusHC12::sendBytes(uint8_t *data, uint8_t len) { write(data, len); }

int NiusHC12::available() { return isReady() ? _serial->available() : 0; }

String NiusHC12::receive(uint32_t timeoutMs) {
    char data[65];
    const size_t received = read(reinterpret_cast<uint8_t *>(data), sizeof(data) - 1, timeoutMs);
    data[received] = '\0';
    return String(data);
}

int NiusHC12::readByte() { return isReady() ? _serial->read() : -1; }

bool NiusHC12::setChannel(uint8_t channel) {
    if (channel < 1 || channel > 100) return false;
    char request[9];
    snprintf(request, sizeof(request), "AT+C%03u", static_cast<unsigned>(channel));
    char response[24];
    return command(request, response, sizeof(response)) && responseOk(response);
}

bool NiusHC12::setPower(uint8_t level) {
    if (level < 1 || level > 8) return false;
    char request[8];
    snprintf(request, sizeof(request), "AT+P%u", static_cast<unsigned>(level));
    char response[24];
    return command(request, response, sizeof(response)) && responseOk(response);
}

bool NiusHC12::setBaud(uint32_t baud) {
    if (!validBaud(baud)) return false;
    char request[18];
    snprintf(request, sizeof(request), "AT+B%lu", static_cast<unsigned long>(baud));
    char response[32];
    if (!command(request, response, sizeof(response)) || !responseOk(response)) return false;
    _baudRate = baud;
    _endSerial(_serialObject);
    _beginSerial(_serialObject, _baudRate);
    return true;
}

bool NiusHC12::setMode(uint8_t mode) {
    if (mode < NIUS_HC12_FU1 || mode > NIUS_HC12_FU4) return false;
    char request[9];
    snprintf(request, sizeof(request), "AT+FU%u", static_cast<unsigned>(mode));
    char response[24];
    return command(request, response, sizeof(response)) && responseOk(response);
}

uint8_t NiusHC12::getChannel() {
    char response[24];
    if (!command("AT+RC", response, sizeof(response))) return 0;
    const char *value = strstr(response, "OK+RC");
    if (value == NULL) value = strstr(response, "OK+C");
    if (value == NULL) return 0;
    value += value[3] == 'R' ? 5 : 4;
    unsigned channel = 0;
    while (*value >= '0' && *value <= '9') channel = channel * 10 + (*value++ - '0');
    return channel >= 1 && channel <= 100 ? static_cast<uint8_t>(channel) : 0;
}

bool NiusHC12::enterATMode() {
    if (_atMode) return true;
    digitalWrite(_setPin, LOW);
    delay(50);
    drainInput();
    _atMode = true;
    return true;
}

void NiusHC12::exitATMode() {
    if (!_atMode) return;
    digitalWrite(_setPin, HIGH);
    delay(80);
    _atMode = false;
}

void NiusHC12::sendAT(String cmd) {
    if (!_atMode) return;
    _serial->write(reinterpret_cast<const uint8_t *>(cmd.c_str()), cmd.length());
    _serial->flush();
}

String NiusHC12::readResponse(uint32_t timeoutMs) {
    char response[65];
    readResponse(response, sizeof(response), timeoutMs);
    return String(response);
}

size_t NiusHC12::readResponse(char *destination, size_t capacity, uint32_t timeoutMs) {
    if (destination == NULL || capacity == 0) return 0;
    const uint32_t start = millis();
    uint32_t lastByte = start;
    bool sawByte = false;
    size_t stored = 0;
    while (static_cast<uint32_t>(millis() - start) < timeoutMs) {
        while (_serial->available() > 0) {
            const int value = _serial->read();
            if (value < 0) continue;
            sawByte = true;
            lastByte = millis();
            if (stored + 1 < capacity) destination[stored++] = static_cast<char>(value);
        }
        if (sawByte && static_cast<uint32_t>(millis() - lastByte) >= 20) break;
        delay(1);
    }
    destination[stored] = '\0';
    return stored;
}

void NiusHC12::drainInput() {
    while (_serial->available() > 0) (void)_serial->read();
}

bool NiusHC12::command(
    const char *request, char *response, size_t capacity, uint32_t timeoutMs) {
    if (request == NULL || response == NULL || capacity == 0 || !enterATMode()) return false;
    _serial->write(reinterpret_cast<const uint8_t *>(request), strlen(request));
    _serial->flush();
    const size_t received = readResponse(response, capacity, timeoutMs);
    exitATMode();
    return received != 0;
}

bool NiusHC12::responseOk(const char *response) {
    return response != NULL && strstr(response, "OK") != NULL;
}

bool NiusHC12::validBaud(uint32_t baud) {
    const uint32_t rates[] = {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
    for (size_t i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i) {
        if (rates[i] == baud) return true;
    }
    return false;
}
