#pragma once

// Copy this file to config.h and set your local Wi-Fi and backend values.
// Never commit real passwords, API keys, or private certificates.
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define ANALYSIS_API_URL "https://your-backend.example/api/analyze"

// Paste the PEM root CA certificate that validates your HTTPS backend here.
// Do not use setInsecure() in deployed devices.
#define API_ROOT_CA_CERT "-----BEGIN CERTIFICATE-----\nREPLACE_WITH_TRUSTED_CA_CERTIFICATE\n-----END CERTIFICATE-----\n"
