#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define AP_SSID "ESP32-Deauther"
#define AP_PASS "ChangeThisPassword"
#define LED 2
#define SERIAL_DEBUG
#define CHANNEL_MAX 13
#define NUM_FRAMES_PER_DEAUTH 16
#define DEAUTH_BLINK_TIMES 2
#define DEAUTH_BLINK_DURATION 20

#define MAX_NETWORKS 10
#define MIN_REASON_CODE 0
#define MAX_REASON_CODE 255
#define MAX_SSID_LENGTH 32
#define MAX_CHANNEL 14
#define MIN_CHANNEL 1
#define DEFAULT_CHANNEL 1

#define MIN(a, b) ((a) < (b) ? (a) : (b))

void blink_led(int num_times, int blink_duration);

#endif
