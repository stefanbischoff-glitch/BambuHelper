#pragma once

#include <esp_arduino_version.h>
#include <WiFiClientSecure.h>

extern const uint8_t rootca_crt_bundle_start[] asm("_binary_x509_crt_bundle_start");

inline void setPlatformCaBundle(WiFiClientSecure& client) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  extern const uint8_t rootca_crt_bundle_end[] asm("_binary_x509_crt_bundle_end");
  const auto size = reinterpret_cast<uintptr_t>(rootca_crt_bundle_end) -
                    reinterpret_cast<uintptr_t>(rootca_crt_bundle_start);
  client.setCACertBundle(rootca_crt_bundle_start, size);
#else
  client.setCACertBundle(rootca_crt_bundle_start);
#endif
}
