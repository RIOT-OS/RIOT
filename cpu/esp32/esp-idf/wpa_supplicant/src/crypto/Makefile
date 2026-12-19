MODULE = esp_idf_wpa_supplicant_crypto

# source file list to be compiled as configured in component.mk
ESP32_SDK_SRC = \
  components/wpa_supplicant/src/crypto/aes-cbc.c \
  components/wpa_supplicant/src/crypto/aes-ccm.c \
  components/wpa_supplicant/src/crypto/aes-ctr.c \
  components/wpa_supplicant/src/crypto/aes-gcm.c \
  components/wpa_supplicant/src/crypto/aes-internal.c \
  components/wpa_supplicant/src/crypto/aes-internal-dec.c \
  components/wpa_supplicant/src/crypto/aes-internal-enc.c \
  components/wpa_supplicant/src/crypto/aes-omac1.c \
  components/wpa_supplicant/src/crypto/aes-siv.c \
  components/wpa_supplicant/src/crypto/aes-unwrap.c \
  components/wpa_supplicant/src/crypto/aes-wrap.c \
  components/wpa_supplicant/src/crypto/ccmp.c \
  components/wpa_supplicant/src/crypto/crypto_internal.c \
  components/wpa_supplicant/src/crypto/crypto_internal-cipher.c \
  components/wpa_supplicant/src/crypto/crypto_internal-modexp.c \
  components/wpa_supplicant/src/crypto/crypto_internal-rsa.c \
  components/wpa_supplicant/src/crypto/crypto_ops.c \
  components/wpa_supplicant/src/crypto/des-internal.c \
  components/wpa_supplicant/src/crypto/dh_group5.c \
  components/wpa_supplicant/src/crypto/dh_groups.c \
  components/wpa_supplicant/src/crypto/md4-internal.c \
  components/wpa_supplicant/src/crypto/md5.c \
  components/wpa_supplicant/src/crypto/md5-internal.c \
  components/wpa_supplicant/src/crypto/ms_funcs.c \
  components/wpa_supplicant/src/crypto/rc4.c \
  components/wpa_supplicant/src/crypto/sha1.c \
  components/wpa_supplicant/src/crypto/sha1-internal.c \
  components/wpa_supplicant/src/crypto/sha1-pbkdf2.c \
  components/wpa_supplicant/src/crypto/sha1-prf.c \
  components/wpa_supplicant/src/crypto/sha1-tlsprf.c \
  components/wpa_supplicant/src/crypto/sha1-tprf.c \
  components/wpa_supplicant/src/crypto/sha256.c \
  components/wpa_supplicant/src/crypto/sha256-internal.c \
  components/wpa_supplicant/src/crypto/sha256-kdf.c \
  components/wpa_supplicant/src/crypto/sha256-prf.c \
  components/wpa_supplicant/src/crypto/sha256-tlsprf.c \
  components/wpa_supplicant/src/crypto/sha384-internal.c \
  components/wpa_supplicant/src/crypto/sha384-prf.c \
  components/wpa_supplicant/src/crypto/sha384-tlsprf.c \
  components/wpa_supplicant/src/crypto/sha512-internal.c \
  components/wpa_supplicant/src/crypto/tls_internal.c \
  #

# this module is not (yet) expected to pass static analysis
MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

include $(ESP_IDF_WPA_SUPPLICANT_PATH)/esp_idf_wpa_supplicant.mk
