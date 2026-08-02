/* HC-12 transparent UART radio with bounded AT-command and data paths. */
#ifndef NIUS_HC12_H
#define NIUS_HC12_H

#include <Arduino.h>
#include "../../NiusBase.h"

#define NIUS_HC12_FU1 1
#define NIUS_HC12_FU2 2
#define NIUS_HC12_FU3 3
#define NIUS_HC12_FU4 4

class NiusHC12 : public NiusBase {
public:
    /* The serial object remains caller-owned. HardwareSerial and SoftwareSerial
     * both satisfy this constructor; no heap object or hidden UART is created. */
    template <typename SerialT>
    NiusHC12(SerialT &serial, uint8_t setPin, uint32_t baudRate = 9600)
        : _serial(static_cast<Stream *>(&serial)),
          _serialObject(static_cast<void *>(&serial)),
          _beginSerial(&beginSerial<SerialT>),
          _endSerial(&endSerial<SerialT>),
          _setPin(setPin),
          _baudRate(baudRate),
          _atMode(false),
          _ready(false) {}

    bool begin();
    bool isReady();
    void reset();
    String getVersion();

    /* Allocation-free data plane. A zero timeout is non-blocking. */
    size_t write(const uint8_t *data, size_t length);
    size_t read(uint8_t *destination, size_t capacity, uint32_t timeoutMs = 0);

    /* Backward-compatible String helpers. */
    void send(String data);
    void sendBytes(uint8_t *data, uint8_t len);
    int available();
    String receive(uint32_t timeoutMs = 100);
    int readByte();

    bool setChannel(uint8_t channel);
    bool setPower(uint8_t level);
    bool setBaud(uint32_t baud);
    bool setMode(uint8_t mode);
    uint8_t getChannel();

    bool enterATMode();
    void exitATMode();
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
    uint8_t _setPin;
    uint32_t _baudRate;
    bool _atMode;
    bool _ready;

    void drainInput();
    bool command(const char *request, char *response, size_t capacity,
                 uint32_t timeoutMs = 500);
    static bool responseOk(const char *response);
    static bool validBaud(uint32_t baud);
};

#endif
