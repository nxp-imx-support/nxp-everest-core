// SPDX-License-Identifier: Apache-2.0
// Copyright 2020 - 2023 Pionix GmbH and Contributors to EVerest
// Copyright 2025-2026 NXP

#include "evSerial.h"

#include <cerrno>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#include <fcntl.h>
#include <unistd.h>

namespace {
// Minimum interval between consecutive powermeter publishes. The Sigboard
// emits PowerMeter frames at mains-cycle rate (~50 Hz), which saturates the
// evse_manager MQTT queue under ISO 15118-20. Throttling here matches the
// ~1 Hz cadence.
constexpr auto kPowermeterPublishInterval = std::chrono::milliseconds{1000};
} // namespace

evSerial::evSerial() {
    fd = 0;
    baud = 0;
    loc = buffer_across;
    clock_gettime(CLOCK_MONOTONIC_RAW, &last_message);
}

evSerial::~evSerial() {  
    if (fd)
        close(fd);
}

bool evSerial::openDevice(const char* device, int _baud) {

    fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        printf("Serial: error %d opening %s: %s\n", errno, device, strerror(errno));
        return false;
    }
    
    switch (_baud) {
    case 9600:
        baud = B9600;
        break;
    case 19200:
        baud = B19200;
        break;
    case 38400:
        baud = B38400;
        break;
    case 57600:
        baud = B57600;
        break;
    case 115200:
        baud = B115200;
        break;
    case 230400:
        baud = B230400;
        break;
    default:
        baud = 0;
        return false;
    }

    return setSerialAttributes();
}

void evSerial::checkMeterConfig(bool meter_present){
    list_no = 5 + (int) meter_present;
}

void evSerial::debugMode(bool debug_val){
    debug = debug_val;
}

bool evSerial::setSerialAttributes() {
    struct termios tty;
    
    if (tcgetattr(fd, &tty) != 0) {
        printf("Serial: error %d from tcgetattr\n", errno);
        return false;
    }

    cfsetospeed(&tty, baud);
    cfsetispeed(&tty, baud);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8; // 8-bit chars
    // disable IGNBRK for mismatched speed tests; otherwise receive break
    // as \000 chars
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON | IXOFF | IXANY);
    tty.c_lflag = 0;     // no signaling chars, no echo,
                         // no canonical processing
    tty.c_oflag = 0;     // no remapping, no delays
    tty.c_cc[VMIN] = 0;  // read blocks
    tty.c_cc[VTIME] = 0.5; // 0.5 seconds read timeout

    tty.c_cflag |= (CLOCAL | CREAD);   // ignore modem controls,
                                       // enable reading
    tty.c_cflag &= ~(PARENB | PARODD); // shut off parity
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        printf("Serial: error %d from tcsetattr\n", errno);
        return false;
    }
    printf("Success setting tcsetattr\n");
    
    return true;
}

void evSerial::run() {
    readThreadHandle = std::thread(&evSerial::readThread, this);
    writeThreadHandle = std::thread(&evSerial::writeThread, this);
}

void evSerial::readThread() {
    uint8_t buf[RX_BUFFER_SIZE];
    int n, a = 0;
    uint64_t delta_ms;
    struct timespec start_point, end_point;
    auto last_powermeter_publish = std::chrono::steady_clock::time_point{};
    
    while(true) {
        if(read_turn) {
            turn_mutex.lock();

            delta_ms = 0;
            clock_gettime(CLOCK_MONOTONIC_RAW, &start_point);
            while(delta_ms <= time_delay && !message_found){
                if (fd > 0) {
                    n = read(fd, buf, sizeof(buf));
                    if(n > 0) {
                        if(debug){
                            printf("Read operation\n");
                            for (int i = 0; i < n; i++)
                                printf("Read buffer: %c with value %d", buf[i], buf[i]);
                            printf("\nStart scan\n");
                        }
                        scanMessages(buf, n);
                    }
                }

                if (power_data_recv){
                    const auto now = std::chrono::steady_clock::now();
                    if (now - last_powermeter_publish >= kPowermeterPublishInterval) {
                        signalPowerMeter(power_meter);
                        last_powermeter_publish = now;
                    }
                    power_data_recv = false;
                }

                clock_gettime(CLOCK_MONOTONIC_RAW, &end_point);
                delta_ms = (end_point.tv_sec - start_point.tv_sec) * 1000 + (end_point.tv_nsec - start_point.tv_nsec) / 1000000;
            }

            if(n <= 0)
            {
                printf("Read ret code is %d\n", n);
            }
            if(!message_found){
                printf("Message was not found\n");
                retry = true;
            }
            if(debug) {
                printf("Finished read turn\n");
            }
            read_turn = false;
            turn_mutex.unlock();
        }
        else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}



void evSerial::writeThread() {
    int i = 0;

    while(true)
    {
        if (!read_turn){
            turn_mutex.lock();
            if(debug) {
                printf("Write loop\n");
            }
            if(fd > 0){
                if(retry) {
                    printf("Rewriting failed message, %d, %d\n", last_index, last_val);
                    writeSeq(last_index,last_val);
                    retry = false;
                }
                else {
                    if(relay_cmd){
                        writeSeq(7 - relay_val,0);
                        relay_cmd = false;
                    }
                    else if(pwm_cmd) {
                        writeSeq(8,pwm_val);
                        pwm_cmd = false;
                    }
                    else {
                        writeSeq(i,0);
                        i++;
                        if(i>=list_no) {
                            i = 0;
                        }
                    }
                }
            }

            message_found = false;
            if (debug) {
                printf("Finished write turn\n");
            }
            read_turn = true;
            turn_mutex.unlock();
        }
        else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}

void evSerial::writeSeq(int i, int val) {


        switch (i)
            {
            case 0:
                write(fd, "b\r", sizeof(uint8_t) * 2);
                time_delay = 1500;
                last_cmd = 'b';
                break;
            case 1:
                write(fd, "c\r", sizeof(uint8_t) * 2);
                time_delay = 1500;
                last_cmd = 'c';
                break;
            case 2:
                write(fd, "d\r", sizeof(uint8_t) * 2);
                time_delay = 1500;
                last_cmd = 'd';
                break;
            case 3:
                write(fd, "e\r", sizeof(uint8_t) * 2);
                time_delay = 1500;
                last_cmd = 'e';  
                break;
            case 4:
                write(fd, "f\r", sizeof(uint8_t) * 2);
                time_delay = 1500;
                last_cmd = 'f';
                break;
            case 5:
                write(fd, "0\r", sizeof(uint8_t) * 2);
                time_delay = 6500; //6500 recommended
                last_cmd = '0';
                break;
            case 6:
                write(fd, "j\r", sizeof(uint8_t) * 2);
                time_delay = 5000;
                last_cmd = 'j';
                break;
            case 7:
                write(fd, "k\r", sizeof(uint8_t) * 2);
                time_delay = 5000;
                last_cmd = 'k';
                break;
            case 8:
                uint8_t buf[8];
                sprintf((char*) buf, "i%.5d\r", val);
                write(fd, buf, sizeof(uint8_t) * strlen((char*)buf));
                time_delay = 1500;
                last_cmd = 'i';
                last_val = val;
                break;
            default:
                last_cmd = 'n';
                last_val = 0;
                break;
            }
            last_index = i;
            if(debug) {
                printf("Sent cmd  %d [%c]\n", last_val, last_cmd);
            }
}

void evSerial::scanMessages(uint8_t* buf,int len) {
    int i = 0, j = 0, remnant_dist = 0, msg_len=0;
    uint8_t message[MAX_RX_DATA_SIZE];

    remnant_dist = (loc - buffer_across) / sizeof(uint8_t);

    while(i < len) {
        if(buf[i] == (uint8_t)'\r') {
            if(loc != buffer_across) {
                memcpy(message, buffer_across, sizeof(uint8_t) * remnant_dist);
                msg_len += remnant_dist;
                loc = buffer_across;
                remnant_dist = 0;
            }

            memcpy(message + msg_len * sizeof(uint8_t), buf+j, sizeof(uint8_t)*(i-j));
            msg_len = msg_len + i-j;
            j = i+1;
        
            parseMessage(message,msg_len);
            msg_len = 0;
        }
        i++;
    }

    if(j < i) {
        memcpy(loc, buf + j*sizeof(uint8_t), sizeof(uint8_t)*(i-j));
        loc = loc + sizeof(uint8_t)*(i-j);
    }
}

void evSerial::parseMessage(uint8_t* buf,int len) {
    uint8_t rx_data[MAX_RX_DATA_SIZE];
    volatile uint8_t rx_cmd = (uint8_t) '@';
	int i,j = 0;
    bool cmd_start = false;

    for(i = 0; i < MAX_RX_DATA_SIZE-1; i++)
    {
        rx_data[i] = (uint8_t) ' ';
    }

    rx_data[MAX_RX_DATA_SIZE-1] = (uint8_t) '\0';

    i = 0;

    while(i < len) {
        if(buf[i] == (uint8_t) '[') {
            cmd_start = true;
        }
        else if(buf[i] == (uint8_t) ']') {
            rx_data[j] = '\0';
            j = 0;
            if (debug) {
                printf("Message is %s[%c]\n", rx_data, rx_cmd);
            }
            processResponse(rx_data,rx_cmd);
            cmd_start = false;
        }
        else{
            if(!cmd_start) {
                rx_data[j] = buf[i];
                j++;
            }
            else {
                if(buf[i] != (uint8_t) '[' && buf[i] != (uint8_t) ']') {
                    rx_cmd = buf[i];
                }
            }
        }
        i++;
    }
}

void evSerial::processResponse(uint8_t* data,uint8_t cmd) {

    float time_diff = 0;

    switch (cmd)
    {
    case 'b':
        // get PP_State
        if(!data[0]) {
            signalPPState(PpState_STATE_NC);
        }
        else {
            signalPPState(PpState_STATE_32A);
        }
        // printf("PP State is %d \n", atoi((const char*)data));
        break;
    case 'c':
        // get CP_State
        signalCPState(CpState(atoi((const char*)data)));
        // printf("CP State is %d \n", atoi((const char*)data));
        break;
    case 'd':
        // get GFCI_Value
        //signalErrorFlags(msg_in.payload.error_flags);
        // printf("GFCI State is %d \n", atoi((const char*)data));
        break;
    case 'e':
        // get CP_ADC_Value
        // printf("CP Value is %d \n", atoi((const char*)data));
        break;
    case 'f':
        // get PP_ADC_Value
        // FIXME: read PP value and crosscecheck 
        // printf("PP Value is %d \n", atoi((const char*)data));
        break;
    case 'i':
        // set CP_PWM value
        // printf("CP PWM is %d \n", atoi((const char*)data));
        break;
    case 'j':
        // close relay
        // signalRelaisState(true); // NOTE: Relay functionality has been deactivated for safety reasons.
        break;
    case 'k':
        // open relay
        // signalRelaisState(false); // NOTE: Relay functionality has been deactivated for safety reasons.
        break;
    case 'l':
        // sleep notification
        printf("Sigboard entered sleep \n");
        break; 
    case 'v':
        // get sigboard SW version
        printf("Sigboard SW version:%s \n", data);
        break;
    case 'w':
        // get sigboard HW version
        printf("Sigboard HW version:%s \n", data);
        break;
    case '1':
        // get I data from meter
        power_data_recv = true;
        power_meter.irmsL1 = atof((const char*)data);
        power_meter.irmsN = atof((const char*)data);        
        break;
    case '2':
        // get U data from meter
        power_data_recv = true;
        power_meter.vrmsL1 = atof((const char*)data);
        break;
    case '3':
        // get P data from meter
        clock_gettime(CLOCK_MONOTONIC_RAW, &current_message);
        power_data_recv = true;
        time_diff = (float)(current_message.tv_sec - last_message.tv_sec + (float)(current_message.tv_nsec - last_message.tv_nsec) / 1000000000) / 3600;
        power_meter.wattL1 = atof((const char*)data);
        power_meter.wattHrL1 += power_meter.wattL1 * time_diff;
        power_meter.totalWattHr = power_meter.wattHrL1;
        last_message.tv_sec = current_message.tv_sec;
        last_message.tv_nsec = current_message.tv_nsec;
        break;
    case '4':
        // get State data from meter
        break;        
    case 'n':
        // not recognised command
        printf("Command not recognised \n");
        break;                                                                      
    default:
        printf("processResponse:Data %s is for command %c \n", data, cmd);
        break;
    }

    if(last_cmd == cmd || ((cmd - last_cmd) > 0 && (cmd - last_cmd) < 4 && last_cmd == '0'))
        message_found = true;
}

void evSerial::setPWM(uint32_t dc) {
    pwm_val = dc;
    pwm_cmd = true;
    while(pwm_cmd){
        // wait for pwm_cmd to be processed
    }
    if(debug) {
        printf("PWM command sent as: %d \n", dc);
    }
}

void evSerial::allowPowerOn(bool p) {
    relay_val = p;
    relay_cmd = false;
    signalRelaisState(p); // NOTE: Relay functionality has been deactivated for safety reasons.
    while(relay_cmd){
        // wait for relay_cmd to be processed
    } 
}
