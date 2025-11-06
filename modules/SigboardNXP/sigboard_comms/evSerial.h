// SPDX-License-Identifier: Apache-2.0
// Copyright 2020 - 2021 Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP

#ifndef YETI_SERIAL
#define YETI_SERIAL

#include "sigboard.h"
#include <date/date.h>
#include <date/tz.h>
#include <sigslot/signal.hpp>
#include <sys/time.h>
#include <stdint.h>
#include <termios.h>
#include <utils/thread.hpp>

#define RX_BUFFER_SIZE 2048
#define MAX_RX_DATA_SIZE 128

class evSerial {

public:
    evSerial();
    ~evSerial();

    bool openDevice(const char* device, int baud);
    bool is_open() {
        return fd > 0;
    };

    void writeThread();
    void readThread();
    void writeSeq(int i, int val);
    void run();

    void debugMode(bool debug_val);
    void checkMeterConfig(bool meter_present);
    void setPWM(uint32_t dc);
    void allowPowerOn(bool p);
    
    sigslot::signal<PowerMeter> signalPowerMeter;
    sigslot::signal<CpState> signalCPState;
    sigslot::signal<PpState> signalPPState;
    sigslot::signal<ErrorFlags> signalErrorFlags;
    sigslot::signal<bool> signalRelaisState;

private:
    // Serial interface
    bool setSerialAttributes();
    int baud,fd;
    int list_no = 5;
    int time_delay = 10000;
    uint8_t buffer_across[MAX_RX_DATA_SIZE], *loc;
    void scanMessages(uint8_t* buf, int len);
    void parseMessage(uint8_t* buf, int len);
    void processResponse(uint8_t* data,uint8_t cmd);

    volatile bool power_data_recv = false, read_turn = false, message_found = false, retry = false, debug = false;
    volatile bool pwm_cmd = false, relay_cmd = false, relay_val = false;
    volatile uint8_t last_cmd = 'b', last_index = 0;
    volatile uint32_t last_val = 0, pwm_val = 0;
    PowerMeter power_meter;
    struct timespec last_message, current_message;

    // Threads for writing/reading from serial port
    Everest::Thread writeThreadHandle;
    Everest::Thread readThreadHandle;
    std::mutex write_mutex, turn_mutex;

};

#endif