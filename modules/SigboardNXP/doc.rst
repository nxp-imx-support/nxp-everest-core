.. _everest_modules_handwritten_SigboardNXP:

*******************************************
SigboardNXP
*******************************************

See also module's :ref:`auto-generated reference <everest_modules_SigboardNXP>`.
The module ``SigboardNXP`` is a board support driver for NXP EVSE-SIG-BRD2X with software version 1.2.0.

Communication between the EVSE-SIG-BRD2X microcontroller and this driver module
===============================================================================

The hardware connection between EVSE-SIG-BRD2X and i.MX93 (the board running EVerest and
this module) is 3.3V TTL UART (from the scope of this module). Besides these, there are additional lines for the NFC, HPGP, SE050 and meter functionalities.

.. note::
 For more information on how to connect the peripherals, consult the ``EasyEVSE User Guide and User Manual`` :

 https://www.nxp.com/design/design-center/development-boards-and-designs/EV-CHRG-STN-MPU

The default configuration is 115200 bps 8N1.

Protocol
========

EVerest can send commands to EVSE-SIG-BRD2X and EVSE-SIG-BRD2X responds with data and events back
to EVerest. The current protocol parser supports the EVSE-SIG-BRD2X SW version 1.2.0 only.

.. note::
 For other EVSE-SIG-BRD2X SW versions, check the **UART commands** subchapter in the **EVSE-SIG-BRD2X Board User Manual** and modify the behaviour in ``sigboard_comms/evSerial.cpp``.

 https://www.nxp.com/design/design-center/development-boards-and-designs/EVSE-SIG-BRD

EVerest has to query the EVSE-SIG-BRD2X periodically for the data, as the EVSE-SIG-BRD2X does not advertise the data.
The query has to look like this:

|

.. list-table::
    :header-rows: 1
    :align: center

    * - Command code
      - Optional parameter
      - 0x0D 
    * - (1 byte)
      - (N bytes)
      - (1 byte)

|

The response has the following format:

.. list-table::
    :header-rows: 1
    :align: center

    * - Response data
      - 0x5B
      - Response data 

        (Command code)
      - 0x5D
      - 0x0D 
    * - (M bytes)
      - (1 byte)
      - (1 byte)
      - (1 byte)
      - (1 byte)

.. caution:: 
  **EVSE-SIG-BRD2X works strictly in a low level control mode, it needs to be controlled from EVerest; 
  this means that in the event of EVerest or module crash, the EVSE-SIG-BRD2X will act according to the last commands.**

EVSE-SIG-BRD2X supports the following read access:

- CP state and ADC value
- PP state and ADC value
- GFCI state
- Meter data: Voltage, Current, Power on L1
  
EVSE-SIG-BRD2X supports the following write access:

- PWM duty cycle
- Relay on / off

EVSE-SIG-BRD2X also sends some unrequested messages whenever one of these events happen:

- PP state change
- GFCI state change
- EVSE-SIG-BRD2X entered sleep