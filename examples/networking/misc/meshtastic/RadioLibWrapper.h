#pragma once

#include "RadioLib.h"
#include "board.h"
#include "radiolib_riotos.h"
#include "radiolib_riotos_params.h"
#include "PhysicalLayerMock.h"

class RadioLibWrapper {
private: // variables
    RiotHal *_hal;
    Module *_mod;
    SX1276 *_radio;
    PhysicalLayer* _phy_layer;

public: // Constructors and Destructors
    RadioLibWrapper(): _hal(nullptr), _mod(nullptr), _radio(nullptr), _phy_layer(nullptr)
    {
#ifdef NATIVE
        _phy_layer = new PhysicalLayerMock();
#else
        _hal = new RiotHal(CONFIG_RADIOLIB_SPI, CONFIG_RADIOLIB_SPI_CLK);
        _mod = new Module(_hal, CONFIG_RADIOLIB_SPI_NSS, CONFIG_RADIOLIB_IRQ, CONFIG_RADIOLIB_RESET,
                          CONFIG_RADIOLIB_GPIO);
        _radio = new SX1276(_mod);
        // initialize physical radio
        int16_t state = _radio->begin();
        if (state != RADIOLIB_ERR_NONE) {
            assert(false && "RadioLibWrapper: Failed to initialize radio");
            return;
        }
        state = _radio->setFrequency(CONFIG_RADIOLIB_FREQ);
        if (state != RADIOLIB_ERR_NONE) {
            assert(false && "RadioLibWrapper: Failed to set frequency");
            return;
        }
        _phy_layer = _radio;
#endif
    }
    virtual ~RadioLibWrapper(){
        if (_radio) {
            delete _radio;
            _radio = nullptr;
        }
        if (_mod) {
            delete _mod;
            _mod = nullptr;
        }
        if (_hal) {
            delete _hal;
            _hal = nullptr;
        }
    }

public:
    PhysicalLayer *getPhysicalLayer()
    {
        return _phy_layer;
    }
};
