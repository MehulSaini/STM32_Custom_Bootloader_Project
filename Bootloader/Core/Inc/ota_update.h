/**
* @file ota_update.h
* @brief Definitions and Types for ota_update.c
*
* This module provides includes, definitions, structures
* and typedef enums for use in ota_update.c
*
* @note CRC validation is not implemented in this source.
*
* @author Mehul_Saini
* @date 2026-02-18
*/

#ifndef INC_ETX_OTA_UPDATE_H_
#define INC_ETX_OTA_UPDATE_H_

#include "bootloader_func.h"

/** @brief Start of Frame byte for OTA packet */
#define OTA_SOF  0xAA

/** @brief End of Frame byte for OTA packet */
#define OTA_EOF  0xBB

/** @brief ACK response (packet received successfully) */
#define OTA_ACK  0x00

/** @brief @brief NACK response (packet rejected / invalid) */
#define OTA_NACK 0x01

/** @brief Maximum payload size in OTA packet (bytes) */
#define OTA_DATA_MAX_SIZE (1024)

/** @brief Packet overhead bytes (SOF, EOF, CRC, etc.) */
#define OTA_DATA_OVERHEAD (9)

/** @brief Maximum total OTA packet size (payload + overhead) */
#define OTA_PACKET_MAX_SIZE (OTA_DATA_MAX_SIZE + OTA_DATA_OVERHEAD)

/** @brief OTA exception codes */
typedef enum
{
  OTA_EX_OK  = 0,   ///< Success
  OTA_EX_ERR = 1,   ///< Failure
} OTA_EX_;


/** @brief OTA process states */
typedef enum
{
  OTA_STATE_IDLE   = 0,  ///< Waiting for OTA start
  OTA_STATE_START  = 1,  ///< Start command received
  OTA_STATE_HEADER = 2,  ///< Header packet processing
  OTA_STATE_DATA   = 3,  ///< Data packet processing
  OTA_STATE_END    = 4,  ///< OTA finished
} OTA_STATE_;


/** @brief OTA packet types */
typedef enum
{
  OTA_PACKET_TYPE_CMD      = 0,  ///< Command packet
  OTA_PACKET_TYPE_DATA     = 1,  ///< Data packet
  OTA_PACKET_TYPE_HEADER   = 2,  ///< Header packet
  OTA_PACKET_TYPE_RESPONSE = 3,  ///< Response packet
} OTA_PACKET_TYPE_;


/** @brief OTA command codes */
typedef enum
{
  OTA_CMD_START = 0,  ///< Start OTA session
  OTA_CMD_END   = 1,  ///< End OTA session
  OTA_CMD_ABORT = 2,  ///< Abort OTA session
} OTA_CMD_;


/** @brief OTA firmware metadata information */
typedef struct
{
  uint32_t package_size;  ///< Total firmware size in bytes
  uint32_t package_crc;   ///< CRC of full firmware package
  uint32_t reserved1;     ///< Reserved
  uint32_t reserved2;     ///< Reserved
} __attribute__((packed)) meta_info;


/** @brief OTA command packet format */
typedef struct
{
  uint8_t   sof;          ///< Start of frame
  uint8_t   packet_type;  ///< Packet type
  uint16_t  data_len;     ///< Length of payload
  uint8_t   cmd;          ///< Command code
  uint32_t  crc;          ///< Packet CRC
  uint8_t   eof;          ///< End of frame
} __attribute__((packed)) OTA_COMMAND_;


/** @brief OTA header packet format */
typedef struct
{
  uint8_t     sof;          ///< Start of frame
  uint8_t     packet_type;  ///< Packet type
  uint16_t    data_len;     ///< Length of payload
  meta_info   meta_data;    ///< Firmware metadata
  uint32_t    crc;          ///< Packet CRC
  uint8_t     eof;          ///< End of frame
} __attribute__((packed)) OTA_HEADER_;


/** @brief OTA data packet format */
typedef struct
{
  uint8_t     sof;          ///< Start of frame
  uint8_t     packet_type;  ///< Packet type
  uint16_t    data_len;     ///< Number of bytes in data
  uint8_t     *data;        ///< Pointer to payload data
} __attribute__((packed)) OTA_DATA_;


/** @brief OTA response packet format */
typedef struct
{
  uint8_t   sof;          ///< Start of frame
  uint8_t   packet_type;  ///< Packet type
  uint16_t  data_len;     ///< Length of payload
  uint8_t   status;       ///< OTA status (ACK/NACK)
  uint32_t  crc;          ///< Packet CRC
  uint8_t   eof;          ///< End of frame
} __attribute__((packed)) OTA_RESP_;

/**
 * @brief Downloads the OTA firmware and flashes it into memory.
 *
 * @retval OTA_EX_OK on success, OTA_EX_ERR on failure.
 */
OTA_EX_ Ota_Download_And_Flash( void );

#endif /* INC_ETX_OTA_UPDATE_H_ */
