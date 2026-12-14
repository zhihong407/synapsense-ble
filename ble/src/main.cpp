// BLE test program for SynapSense.
// No IMU needed: type a key in the serial monitor to fake an event.
//   0 = P0 alert   1 = P1 check   f = sensor fault   n = back to normal
// Blue LED on = phone connected. Red LED blinking = alert active.

#include <Arduino.h>
#include <mbed.h>
#include "ble_link.h"

using namespace std::chrono_literals;

// XIAO RGB LED is active low: 1 = off, 0 = on
static mbed::DigitalOut ledRed(digitalPinToPinName(LEDR), 1);
static mbed::DigitalOut ledBlue(digitalPinToPinName(LEDB), 1);

static mbed::Ticker blinker;                 // Recitation 5: Ticker
static volatile bool alerting = false;

static void blink_isr()                      // ISR: GPIO only, no printf
{
    if (alerting) {
        ledRed = !ledRed;
    }
}

static void stop_alert()
{
    alerting = false;
    ledRed = 1;
}

void setup()
{
    Serial.begin(115200);
    ble_link_start();
    blinker.attach(&blink_isr, 250ms);
}

void loop()
{
    ledBlue = ble_link_connected() ? 0 : 1;

    if (Serial.available()) {
        char c = Serial.read();
        switch (c) {
        case '0': alerting = true; ble_link_send("P0 ALERT");       break;
        case '1':                  ble_link_send("P1 ARE YOU OK?"); break;
        case 'f':                  ble_link_send("SENSOR FAULT");   break;
        case 'n': stop_alert();    ble_link_send("MONITORING");     break;
        default: break;
        }
    }

    if (ble_link_take_ack()) {
        Serial.println("Phone ACK received");
        stop_alert();
        ble_link_send("ACK OK");
    }

    delay(20);
}
