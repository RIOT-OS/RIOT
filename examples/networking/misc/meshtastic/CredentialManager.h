#pragma once

#include "Misc.h"

#ifndef CONFIG_MESHTASTIC_NODE_EEPROM_POS
#  define CONFIG_MESHTASTIC_NODE_EEPROM_POS   (0U)
#endif

#ifdef MODULE_PERIPH_EEPROM
#  include "periph/eeprom.h"
#endif


typedef struct {
    uint8_t pub_key[32];
    uint8_t priv_key[32];
    bool listening;
} meshtastic_creds_t;


class CredentialManager {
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

    static void display_creds(const meshtastic_creds_t *settings)
    {
        printf("Your PUBLIC key (share this with other nodes):\n");
        Misc::printHex(settings->pub_key, sizeof(settings->pub_key));
    }



private: // Private Functions
    CredentialManager() = delete;
    virtual ~CredentialManager() = delete;
};
