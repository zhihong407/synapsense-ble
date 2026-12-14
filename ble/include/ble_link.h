#pragma once

// SynapSense BLE link
//
// GATT service   17BBE025-7AD8-4AA4-8DFD-A65F3A77C028
//   Alert  (Read, Notify)  17878C3A-987D-46EF-8B84-FAC5185834C8
//          short text, max 20 chars, e.g. "P0 ALERT"
//   Ack    (Write)         EE1BB7A6-3A7C-4565-BE16-5D216F81B7E9
//          phone writes 01 = "I am OK" / alert acknowledged
//
// All BLE calls run in one dedicated thread fed by an EventQueue,
// so the other modules never touch ArduinoBLE directly.

// Start BLE in its own thread. Call once from setup().
void ble_link_start();

// Queue a short message (max 20 chars) for the phone.
// Safe to call from any thread.
void ble_link_send(const char *text);

// Returns true once after the phone wrote 01 to the Ack characteristic.
bool ble_link_take_ack();

// True while a phone is connected.
bool ble_link_connected();
