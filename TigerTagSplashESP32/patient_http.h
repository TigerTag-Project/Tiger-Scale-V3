#pragma once
// HTTPClient that waits for a slow server without starving the rest of core 0.
//
// While a response body is still on its way, HTTPClient::getString() polls the
// TLS socket in a loop that never blocks: delay(0), connected(), again. The idle
// task of that core then never runs, and five seconds of it is what the task
// watchdog allows -- so a server or a WiFi link that went quiet mid-response
// rebooted the scale. Nothing ended that loop either: a peer that vanished
// without closing would have held it for ever, had the watchdog not been there.
//
// So: sleep one tick whenever there is nothing to read, and hang up once the
// peer has been silent for PATIENT_STALL_MS. That is longer than any setTimeout()
// in this firmware, so the library's own timeouts still fire first where it has
// them.
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#define PATIENT_STALL_MS 20000UL

class PatientTlsClient : public WiFiClientSecure {
    uint32_t _heardMs = 0;   // last time there was something to read
    uint32_t _askedMs = 0;   // last time anyone asked
public:
    uint8_t connected() override {
        if (!WiFiClientSecure::connected()) return 0;
        const uint32_t now = millis();
        // Nobody was waiting a second ago, so this is a new wait: the time a
        // kept-alive connection spent idle between two requests is not silence.
        if (now - _askedMs > 1000) _heardMs = now;
        _askedMs = now;
        if (WiFiClientSecure::available() > 0) { _heardMs = now; return 1; }
        if (now - _heardMs > PATIENT_STALL_MS) {
            Serial.println("[HTTPS] peer silent for too long, hanging up");
            stop();
            return 0;
        }
        vTaskDelay(1);
        return 1;
    }
    // Stream::timedRead(), behind readStringUntil(), spins on this one.
    int read() override {
        const int c = WiFiClientSecure::read();
        if (c < 0) vTaskDelay(1); else _heardMs = millis();
        return c;
    }
    // Counted here too, not only in connected(): most of a trickle arrives during
    // the sleep above and is taken by the read that follows it.
    int read(uint8_t *buf, size_t size) override {
        const int n = WiFiClientSecure::read(buf, size);
        if (n > 0) _heardMs = millis();
        return n;
    }
};

// The client lives in a base listed BEFORE HTTPClient on purpose: bases are
// destroyed in reverse order, and ~HTTPClient() still calls stop() on it.
struct PatientTlsHolder { PatientTlsClient _tls; };

class PatientHTTPClient : private PatientTlsHolder, public HTTPClient {
public:
    using HTTPClient::begin;
    // begin(url) is the form that makes the library build its own client. Same
    // trust as before: without a CA, HTTPClient itself calls setInsecure().
    bool begin(String url) {   // same signature as the base, so it replaces that one
        _tls.setInsecure();
        return HTTPClient::begin(_tls, url);
    }
};

// Every request in the firmware, including the ones not written yet.
#define HTTPClient PatientHTTPClient
