#include <Arduino.h>
#include <ArduinoBLE.h>
#include <mbed.h>
#include <string.h>
#include "ble_link.h"

using namespace std::chrono_literals;

#define SVC_UUID   "17BBE025-7AD8-4AA4-8DFD-A65F3A77C028"
#define ALERT_UUID "17878C3A-987D-46EF-8B84-FAC5185834C8"
#define ACK_UUID   "EE1BB7A6-3A7C-4565-BE16-5D216F81B7E9"

// 20 bytes fits in one notification at the default BLE MTU
#define MSG_LEN 20

static BLEService svc(SVC_UUID);
static BLEStringCharacteristic alertChar(ALERT_UUID, BLERead | BLENotify, MSG_LEN);
static BLEByteCharacteristic ackChar(ACK_UUID, BLEWrite);

// Same pattern as Recitation 7: one thread runs the queue forever,
// other threads post work into it.
static events::EventQueue queue(16 * EVENTS_EVENT_SIZE);
static rtos::Thread ble_thread(osPriorityBelowNormal, 4096);

static volatile bool ack_flag = false;
static volatile bool connected = false;

struct Msg {
    char text[MSG_LEN + 1];
};
static Msg last_msg = {"MONITORING"};

static void on_connect(BLEDevice central)
{
    (void)central;
    connected = true;
    // Resend the current state, so an alert raised while the phone
    // was away is not lost.
    alertChar.writeValue(last_msg.text);
}

static void on_disconnect(BLEDevice central)
{
    (void)central;
    connected = false;
    BLE.advertise();   // let the phone find us again
}

static void do_init()
{
    if (!BLE.begin()) {
        Serial.println("BLE init failed");
        return;
    }
    BLE.setLocalName("SynapSense");
    BLE.setDeviceName("SynapSense");

    svc.addCharacteristic(alertChar);
    svc.addCharacteristic(ackChar);
    BLE.addService(svc);
    BLE.setAdvertisedService(svc);

    alertChar.writeValue(last_msg.text);
    BLE.setEventHandler(BLEConnected, on_connect);
    BLE.setEventHandler(BLEDisconnected, on_disconnect);

    BLE.advertise();
    Serial.println("BLE advertising as SynapSense");
}

static void do_poll()
{
    BLE.poll();
    if (ackChar.written() && ackChar.value() == 1) {
        ack_flag = true;
    }
}

static void do_send(Msg m)
{
    last_msg = m;
    alertChar.writeValue(m.text);   // notifies subscribed phones
}

void ble_link_start()
{
    queue.call(do_init);
    queue.call_every(10ms, do_poll);
    ble_thread.start(mbed::callback(&queue, &events::EventQueue::dispatch_forever));
}

void ble_link_send(const char *text)
{
    Msg m;
    strncpy(m.text, text, MSG_LEN);
    m.text[MSG_LEN] = '\0';
    queue.call(do_send, m);   // copied into the queue, runs in BLE thread
}

bool ble_link_take_ack()
{
    if (ack_flag) {
        ack_flag = false;
        return true;
    }
    return false;
}

bool ble_link_connected()
{
    return connected;
}
