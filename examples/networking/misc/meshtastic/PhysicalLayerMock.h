#pragma once

#include <cstdio>

#include "RadioLib.h"

class PhysicalLayerMock : public PhysicalLayer {
private:
    bool printFunctionCalls_;
    uint8_t randomByte_;
    void (*packetReceivedAction_)(void);

    void printFunctionCall(const char *functionName) const
    {
        if (printFunctionCalls_) {
            printf("PhysicalLayerMock::%s\n", functionName);
        }
    }

public:
    explicit PhysicalLayerMock(bool printFunctionCalls = false)
        : printFunctionCalls_(printFunctionCalls)
        , randomByte_(0)
        , packetReceivedAction_(nullptr)
    {
    }

    ~PhysicalLayerMock() override = default;

    int16_t startReceive() override
    {
        printFunctionCall("startReceive");
        return RADIOLIB_ERR_NONE;
    }

    int16_t startTransmit(const uint8_t *data, size_t len, uint8_t addr = 0) override
    {
        (void)data;
        (void)len;
        (void)addr;
        printFunctionCall("startTransmit");
        return RADIOLIB_ERR_NONE;
    }

    int16_t finishTransmit() override
    {
        printFunctionCall("finishTransmit");
        return RADIOLIB_ERR_NONE;
    }

    int16_t readData(uint8_t *data, size_t len) override
    {
        for (size_t i = 0; i < len; ++i) {
            data[i] = 0;
        }
        printFunctionCall("readData");
        return RADIOLIB_ERR_NONE;
    }

    int16_t setFrequency(float freq) override
    {
        (void)freq;
        printFunctionCall("setFrequency");
        return RADIOLIB_ERR_NONE;
    }

    int16_t setOutputPower(int8_t power) override
    {
        (void)power;
        printFunctionCall("setOutputPower");
        return RADIOLIB_ERR_NONE;
    }

    int16_t checkOutputPower(int8_t power, int8_t *clipped) override
    {
        if (clipped != nullptr) {
            *clipped = power;
        }
        printFunctionCall("checkOutputPower");
        return RADIOLIB_ERR_NONE;
    }

    int16_t setSyncWord(uint8_t *sync, size_t len) override
    {
        (void)sync;
        (void)len;
        printFunctionCall("setSyncWord");
        return RADIOLIB_ERR_NONE;
    }

    int16_t setPreambleLength(size_t len) override
    {
        (void)len;
        printFunctionCall("setPreambleLength");
        return RADIOLIB_ERR_NONE;
    }

    int16_t setDataRate(DataRate_t dr, ModemType_t modem = RADIOLIB_MODEM_NONE) override
    {
        (void)dr;
        (void)modem;
        printFunctionCall("setDataRate");
        return RADIOLIB_ERR_NONE;
    }

    size_t getPacketLength(bool update = true) override
    {
        (void)update;
        printFunctionCall("getPacketLength");
        return 0;
    }

    float getRSSI() override
    {
        printFunctionCall("getRSSI");
        return -100.0f;
    }

    float getSNR() override
    {
        printFunctionCall("getSNR");
        return 0.0f;
    }

    RadioLibTime_t getTimeOnAir(size_t len) override
    {
        printFunctionCall("getTimeOnAir");
        return static_cast<RadioLibTime_t>(len) * 1000UL;
    }

    int16_t scanChannel() override
    {
        printFunctionCall("scanChannel");
        return RADIOLIB_CHANNEL_FREE;
    }

    uint8_t randomByte() override
    {
        printFunctionCall("randomByte");
        return randomByte_++;
    }

    void setPacketReceivedAction(void (*func)(void)) override
    {
        printFunctionCall("setPacketReceivedAction");
        packetReceivedAction_ = func;
    }

    void clearPacketReceivedAction() override
    {
        printFunctionCall("clearPacketReceivedAction");
        packetReceivedAction_ = nullptr;
    }

    int16_t sleep() override
    {
        printFunctionCall("sleep");
        return RADIOLIB_ERR_NONE;
    }

private:
    Module *getMod() override
    {
        return nullptr;
    }
};
