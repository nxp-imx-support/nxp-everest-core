// SPDX-License-Identifier: Apache-2.0
// Copyright 2025 NXP

#include <stdint.h>

/* Enum definitions */
typedef enum _CpState { 
    CpState_STATE_A = 0, 
    CpState_STATE_B = 1, 
    CpState_STATE_C = 2, 
    CpState_STATE_D = 3, 
    CpState_STATE_E = 4, 
    CpState_STATE_F = 5 
} CpState;

typedef enum _PpState { 
    PpState_STATE_NC = 0, 
    PpState_STATE_13A = 1, 
    PpState_STATE_20A = 2, 
    PpState_STATE_32A = 3, 
    PpState_STATE_70A = 4, 
    PpState_STATE_FAULT = 5 
} PpState;

/* Struct definitions */
typedef struct _ErrorFlags { 
    bool diode_fault;
    bool rcd_selftest_failed;
    bool rcd_triggered;
    bool ventilation_not_available;
    bool connector_lock_failed;
    bool cp_signal_fault;
} ErrorFlags;

typedef struct _PowerMeter { 
    uint32_t time_stamp;
    float vrmsL1;
    float vrmsL2;
    float vrmsL3;
    float irmsL1;
    float irmsL2;
    float irmsL3;
    float irmsN;
    float wattHrL1;
    float wattHrL2;
    float wattHrL3;
    float totalWattHr;
    float tempL1;
    float tempL2;
    float tempL3;
    float tempN;
    float wattL1;
    float wattL2;
    float wattL3;
    float freqL1;
    float freqL2;
    float freqL3;
    bool phaseSeqError;
} PowerMeter;

typedef struct _Telemetry { 
    uint32_t cp_voltage_hi;
    uint32_t cp_voltage_lo;
} Telemetry;


/* Helper constants for enums */
#define _CpState_MIN CpState_STATE_A
#define _CpState_MAX CpState_STATE_F
#define _CpState_ARRAYSIZE ((CpState)(CpState_STATE_F+1))

#define _PpState_MIN PpState_STATE_NC
#define _PpState_MAX PpState_STATE_FAULT
#define _PpState_ARRAYSIZE ((PpState)(PpState_STATE_FAULT+1))
