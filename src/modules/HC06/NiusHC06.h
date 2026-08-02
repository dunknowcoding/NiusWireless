/* HC-05 / HC-06 Bluetooth SPP UART bridge with bounded AT and data paths. */
#ifndef NIUS_HC06_H
#define NIUS_HC06_H

#include <Arduino.h>
#include "../../NiusBase.h"

enum NiusHCVariant {
    NIUS_HC_AUTO = 0,
    NIUS_HC05 = 5,
    NIUS_HC06 = 6
};

class NiusHC06 : public NiusBase {
public:
    template <typename SerialT>
    NiusHC06(SerialT &serial, uint32_t baudRate = 9600,
             uint8_t statePin = 0xFF, NiusHCVariant variant = NIUS_HC_AUTO)
        : _serial(static_cast<Stream *>(&serial)),
          _serialObject(static_cast<void *>(&serial)),
          _beginSerial(&beginSerial<SerialT>),
          _endSerial(&endSerial<SerialT>),
          _baudRate(baudRate),
          _statePin(statePin),
          _variant(variant),
          _ready(false) {
        _knownName[0] = '\0';
    }

    bool begin();
    bool isReady();
    void reset();
    String getVersion();

    /* Allocation-free data plane. A zero timeout is non-blocking. */
    size_t write(const uint8_t *data, size_t length);
    size_t read(uint8_t *destination, size_t capacity, uint32_t timeoutMs = 0);

    void send(String data);
    void sendBytes(uint8_t *data, uint8_t len);
    int available();
    String receive();
    int readByte();

    bool setName(String name);
    bool setBaud(uint32_t baud);
    bool setPIN(String pin);
    String getName();
    String getAddress();
    bool isConnected();
    void setStatePin(uint8_t statePin);
    NiusHCVariant variant() const { return _variant; }

    void sendAT(String cmd);
    String readResponse(uint32_t timeoutMs = 500);
    size_t readResponse(char *destination, size_t capacity, uint32_t timeoutMs = 500);

private:
    typedef void (*SerialBegin)(void *, uint32_t);
    typedef void (*SerialEnd)(void *);

    template <typename SerialT>
    static void beginSerial(void *object, uint32_t baud) {
        static_cast<SerialT *>(object)->begin(baud);
    }

    template <typename SerialT>
    static void endSerial(void *object) {
        static_cast<SerialT *>(object)->end();
    }

    Stream *_serial;
    void *_serialObject;
    SerialBegin _beginSerial;
    SerialEnd _endSerial;
    uint32_t _baudRate;
    uint8_t _statePin;
    NiusHCVariant _variant;
    bool _ready;
    char _knownName[21];

    void drainInput();
    bool command(const char *request, bool crlf, char *response, size_t capacity,
                 uint32_t timeoutMs = 500);
    bool commandForVariant(const char *hc05, const char *hc06,
                           char *response, size_t capacity);
    static bool responseOk(const char *response);
    static bool validBaud(uint32_t baud);
    static char hc06BaudCode(uint32_t baud);
};

#endif
