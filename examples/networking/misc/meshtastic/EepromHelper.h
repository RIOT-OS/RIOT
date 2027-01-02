#pragma once

/**
 * @brief   Position of the settings in the EEPROM, if any
 */
#ifndef CONFIG_MESHTASTIC_NODE_EEPROM_POS
#  define CONFIG_MESHTASTIC_NODE_EEPROM_POS   (0U)
#endif

#ifdef MODULE_PERIPH_EEPROM
#  include "periph/eeprom.h"
#endif
typedef struct {
    uint8_t pub_key[16];
    uint8_t priv_key[16];
} meshtastic_creds_t;


class EepromHelper {
public:
    static bool load_creds(meshtastic_creds_t *settings)
    {
#ifdef MODULE_PERIPH_EEPROM
        eeprom_read(CONFIG_MESHTASTIC_NODE_EEPROM_POS, settings, sizeof(meshtastic_creds_t));
        return true;
#else
        return false;
#endif
    }

    static void save_creds(const meshtastic_creds_t &settings)
    {
#ifdef MODULE_PERIPH_EEPROM
        eeprom_write(CONFIG_MESHTASTIC_NODE_EEPROM_POS, &settings, sizeof(meshtastic_creds_t));
#endif
    }

private: // Private Functions
    EepromHelper() = delete;
    virtual ~EepromHelper() = delete;
};
