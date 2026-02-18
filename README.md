# STM32 UART OTA BOOTLOADER + APPLICATION

Author : Mehul Saini
Date   : 10-Feb-2026
Target : STM32F4xx (HAL, STM32CubeIDE)

## 1. OVERVIEW
This project contains:

BOOTLOADER:
- Runs from 0x08000000
- Waits 10 seconds for user button press
- If pressed -> performs UART OTA update
- If not pressed -> jumps to application

APPLICATION:
- Runs from 0x08040000
- Prints version info and blinks LED

## 2. FLASH MEMORY MAP
Bootloader Start : 0x08000000
App Start        : 0x08040000
App End          : 0x08080000

## 3. OTA PACKET FORMAT (UART)
SOF(1) | TYPE(1) | LEN(2) | PAYLOAD(N) | CRC(4) | EOF(1)

SOF  = 0xAA
EOF  = 0xBB
ACK  = 0x00
NACK = 0x01

Packet Types:
- CMD (0)
- DATA (1)
- HEADER (2)
- RESPONSE (3)

Commands:
- START (0)
- END   (1)
- ABORT (2)

## 4. OTA UPDATE FLOW
1) CMD_START
2) HEADER (firmware size + crc)
3) DATA packets (firmware chunks)
4) CMD_END

Bootloader sends ACK/NACK after each packet.

Note: CRC is received but not verified (dummy CRC).

## 5. FLASH WRITING
- Flash is erased only on first data block
- Firmware is written at:
  APP_START + ota_fw_received_size

## 6. APPLICATION BEHAVIOR
- Prints "Application has started!"
- Prints version number
- Blinks Green LED every 1 second

## 7. IMPORTANT NOTES
- Application must be linked at 0x08040000
- Bootloader should set MSP before jump:

  __set_MSP(*(volatile uint32_t *)APP_START);

## 8. KEY FILES
Bootloader:
- bootloader_func.c / bootloader_func.h
- ota_update.c / ota_update.h

Application:
- application_func.c / application_func.h

## 8. HOW TO USE HOST Sender.py
To update Firmware through bootloader
- In the folder "HostPy" ->
	- "Application1.bin"
	- "Sender.py"
- Go to the directory of "Host.py"
- Make sure The .bin of what you want to upload
  and Sender.py are in the same folder and run
  these commands when update is prompted from
  the STM32 Board:

```bash
python sender.py --port COM*Your_COMPort* --baud *Your_Baud_Rate* --bin *Your_Bin_Name*.bin

```bash


```bash
python sender.py --port COM6 --baud 115200 --bin Application1.bin
                 END OF README
```