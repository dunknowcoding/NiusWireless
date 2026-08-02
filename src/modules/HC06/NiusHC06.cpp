#include "NiusHC06.h"

#include <stdio.h>
#include <string.h>

bool NiusHC06::begin() {
    _beginSerial(_serialObject, _baudRate);
    if (_statePin != 0xFF) pinMode(_statePin, INPUT);
    _ready = false;
    char response[48];
    if (_variant == NIUS_HC06 &&
        command("AT", false, response, sizeof(response), 300) && responseOk(response)) {
        _ready = true;
        return true;
    }
    if (_variant == NIUS_HC05 &&
        command("AT", true, response, sizeof(response), 300) && responseOk(response)) {
        _ready = true;
        return true;
    }
    if (_variant != NIUS_HC_AUTO) return false;
    if (command("AT", false, response, sizeof(response), 300) && responseOk(response) &&
        command("AT+VERSION", false, response, sizeof(response), 400) &&
        responseOk(response)) {
        _variant = NIUS_HC06;
        _ready = true;
        return true;
    }
    if (command("AT", true, response, sizeof(response), 300) && responseOk(response)) {
        _variant = NIUS_HC05;
        _ready = true;
        return true;
    }
    return false;
}

bool NiusHC06::isReady() { return _ready; }

void NiusHC06::reset() {
    _endSerial(_serialObject);
    delay(10);
    _beginSerial(_serialObject, _baudRate);
    drainInput();
}

String NiusHC06::getVersion() {
    char response[64];
    if (_variant == NIUS_HC05) {
        if (command("AT+VERSION?", true, response, sizeof(response))) return String(response);
    } else if (command("AT+VERSION", false, response, sizeof(response))) {
        return String(response);
    }
    return String(_variant == NIUS_HC05 ? "HC-05" : "HC-06");
}

size_t NiusHC06::write(const uint8_t *data, size_t length) {
    if (!_ready || (data == NULL && length != 0)) return 0;
    return _serial->write(data, length);
}

size_t NiusHC06::read(uint8_t *destination, size_t capacity, uint32_t timeoutMs) {
    if (!_ready || (destination == NULL && capacity != 0) || capacity == 0) return 0;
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

void NiusHC06::send(String data) {
    write(reinterpret_cast<const uint8_t *>(data.c_str()), data.length());
}

void NiusHC06::sendBytes(uint8_t *data, uint8_t len) { write(data, len); }

int NiusHC06::available() { return _ready ? _serial->available() : 0; }

String NiusHC06::receive() {
    char data[65];
    const size_t received = read(reinterpret_cast<uint8_t *>(data), sizeof(data) - 1, 0);
    data[received] = '\0';
    return String(data);
}

int NiusHC06::readByte() { return _ready ? _serial->read() : -1; }

bool NiusHC06::setName(String name) {
    if (name.length() == 0 || name.length() > 20) return false;
    char hc05[32];
    char hc06[30];
    snprintf(hc05, sizeof(hc05), "AT+NAME=%s", name.c_str());
    snprintf(hc06, sizeof(hc06), "AT+NAME%s", name.c_str());
    char response[48];
    if (!commandForVariant(hc05, hc06, response, sizeof(response))) return false;
    strncpy(_knownName, name.c_str(), sizeof(_knownName) - 1);
    _knownName[sizeof(_knownName) - 1] = '\0';
    return true;
}

bool NiusHC06::setBaud(uint32_t baud) {
    if (!validBaud(baud)) return false;
    char hc05[32];
    char hc06[16];
    snprintf(hc05, sizeof(hc05), "AT+UART=%lu,0,0", static_cast<unsigned long>(baud));
    snprintf(hc06, sizeof(hc06), "AT+BAUD%c", hc06BaudCode(baud));
    char response[48];
    if (!commandForVariant(hc05, hc06, response, sizeof(response))) return false;
    _baudRate = baud;
    _endSerial(_serialObject);
    _beginSerial(_serialObject, _baudRate);
    return true;
}

bool NiusHC06::setPIN(String pin) {
    if (pin.length() != 4) return false;
    for (size_t i = 0; i < 4; ++i) {
        if (pin[i] < '0' || pin[i] > '9') return false;
    }
    char hc05[24];
    char hc06[20];
    snprintf(hc05, sizeof(hc05), "AT+PSWD=%s", pin.c_str());
    snprintf(hc06, sizeof(hc06), "AT+PIN%s", pin.c_str());
    char response[48];
    return commandForVariant(hc05, hc06, response, sizeof(response));
}

String NiusHC06::getName() {
    if (_variant == NIUS_HC05) {
        char response[48];
        if (command("AT+NAME?", true, response, sizeof(response))) return String(response);
    }
    return String(_knownName);
}

String NiusHC06::getAddress() {
    if (_variant != NIUS_HC05) return String("");
    char response[48];
    return command("AT+ADDR?", true, response, sizeof(response))
        ? String(response) : String("");
}

bool NiusHC06::isConnected() {
    return _statePin != 0xFF && digitalRead(_statePin) == HIGH;
}

void NiusHC06::setStatePin(uint8_t statePin) {
    _statePin = statePin;
    if (_statePin != 0xFF) pinMode(_statePin, INPUT);
}

void NiusHC06::sendAT(String cmd) {
    const bool crlf = _variant == NIUS_HC05;
    drainInput();
    _serial->write(reinterpret_cast<const uint8_t *>(cmd.c_str()), cmd.length());
    if (crlf) _serial->write(reinterpret_cast<const uint8_t *>("\r\n"), 2);
    _serial->flush();
}

String NiusHC06::readResponse(uint32_t timeoutMs) {
    char response[65];
    readResponse(response, sizeof(response), timeoutMs);
    return String(response);
}

size_t NiusHC06::readResponse(char *destination, size_t capacity, uint32_t timeoutMs) {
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

void NiusHC06::drainInput() {
    while (_serial->available() > 0) (void)_serial->read();
}

bool NiusHC06::command(
    const char *request, bool crlf, char *response, size_t capacity, uint32_t timeoutMs) {
    if (request == NULL || response == NULL || capacity == 0) return false;
    drainInput();
    _serial->write(reinterpret_cast<const uint8_t *>(request), strlen(request));
    if (crlf) _serial->write(reinterpret_cast<const uint8_t *>("\r\n"), 2);
    _serial->flush();
    return readResponse(response, capacity, timeoutMs) != 0;
}

bool NiusHC06::commandForVariant(
    const char *hc05, const char *hc06, char *response, size_t capacity) {
    if (_variant == NIUS_HC05) {
        return command(hc05, true, response, capacity) && responseOk(response);
    }
    if (_variant == NIUS_HC06) {
        return command(hc06, false, response, capacity) && responseOk(response);
    }
    if (command(hc06, false, response, capacity) && responseOk(response)) {
        _variant = NIUS_HC06;
        return true;
    }
    if (command(hc05, true, response, capacity) && responseOk(response)) {
        _variant = NIUS_HC05;
        return true;
    }
    return false;
}

bool NiusHC06::responseOk(const char *response) {
    return response != NULL && strstr(response, "OK") != NULL;
}

bool NiusHC06::validBaud(uint32_t baud) { return hc06BaudCode(baud) != '\0'; }

char NiusHC06::hc06BaudCode(uint32_t baud) {
    const uint32_t rates[] = {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
    for (size_t i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i) {
        if (rates[i] == baud) return static_cast<char>('1' + i);
    }
    return '\0';
}
