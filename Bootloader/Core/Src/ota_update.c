/**
 * @file ota_update.c
 * @brief OTA firmware download and flash programming module.
 *
 * This module implements a UART-based OTA update mechanism using a simple
 * packet protocol. It receives OTA command/header/data packets, manages the
 * OTA state machine, writes firmware data into application flash memory,
 * and responds with ACK/NACK packets.
 *
 * Packet Format:
 *  - SOF (1 byte)
 *  - Packet Type (1 byte)
 *  - Data Length (2 bytes)
 *  - Payload (N bytes)
 *  - CRC (4 bytes)
 *  - EOF (1 byte)
 *
 * @note CRC validation is not implemented in this source.
 *
 * @author Mehul_Saini
 * @date 2026-02-18
 */

#include "ota_update.h"

/** @brief RX buffer for one OTA packet. */
static uint8_t Rx_Buffer[OTA_PACKET_MAX_SIZE];

/** @brief Current OTA state. */
static OTA_STATE_ ota_state = OTA_STATE_IDLE;

/** @brief Total firmware size (bytes). */
static uint32_t ota_fw_total_size;

/** @brief Firmware CRC32 from header. */
static uint32_t ota_fw_crc;

/** @brief Firmware bytes received/written so far. */
static uint32_t ota_fw_received_size;

/** @brief Declarations done beforehand, Explained further down */
static uint16_t Receive_Chunk( uint8_t *buf, uint16_t max_len );
static OTA_EX_ Process_Data( uint8_t *buf, uint16_t len );
static void Send_Resp( uint8_t type );
static HAL_StatusTypeDef Write_Data_To_Flash( uint8_t *data, uint16_t data_len, bool is_full_image );

/**
 * @brief Receives OTA packets over UART and flashes the firmware image.
 *
 * Initializes OTA context, then repeatedly:
 * - receives one packet via Receive_Chunk()
 * - processes it via Process_Data() (state machine)
 * - sends ACK/NACK using Send_Resp()
 *
 * The loop ends when the OTA state returns to @ref OTA_STATE_IDLE, or on error.
 *
 * @retval OTA_EX_OK on success, OTA_EX_ERR on failure.
 */
OTA_EX_ Ota_Download_And_Flash( void )
{
	OTA_EX_ ret  = OTA_EX_OK;
	uint16_t    len;
	printf("Waiting for the data to be transferred..\r\n");

	ota_fw_total_size    = 0u;
	ota_fw_received_size = 0u;
	ota_fw_crc           = 0u;
	ota_state            = OTA_STATE_START;

	do{
		memset( Rx_Buffer, 0, OTA_PACKET_MAX_SIZE );
		len = Receive_Chunk( Rx_Buffer, OTA_PACKET_MAX_SIZE );
		if( len != 0u ){
			ret = Process_Data( Rx_Buffer, len );
		}
		else{
			ret = OTA_EX_ERR;
		}
		if( ret != OTA_EX_OK ){
			printf("Sending NACK\r\n");
			Send_Resp( OTA_NACK );
			break;
		}
		else{
			Send_Resp( OTA_ACK );
		}
  }while( ota_state != OTA_STATE_IDLE );

  return ret;
}

/**
 * @brief Processes a received OTA packet based on the current OTA state.
 *
 * This function implements the OTA state machine. It handles:
 * - START command reception
 * - HEADER packet parsing (firmware size and CRC)
 * - DATA packet programming into flash
 * - END command reception
 *
 * @param buf Pointer to the received OTA packet buffer.
 * @param len Length of received packet in bytes.
 *
 * @retval OTA_EX_OK  Packet processed successfully.
 * @retval OTA_EX_ERR Invalid packet, invalid state, or flash programming failure.
 */
static OTA_EX_ Process_Data( uint8_t *buf, uint16_t len )
{
	OTA_EX_ ret = OTA_EX_ERR;

	do{
		if( ( buf == NULL ) || ( len == 0u) ){
			break;
		}
		OTA_COMMAND_ *cmd = (OTA_COMMAND_*)buf;
		if( cmd->packet_type == OTA_PACKET_TYPE_CMD ){
			if( cmd->cmd == OTA_CMD_ABORT ){
				break;
			}
		}
		switch( ota_state ){

			case OTA_STATE_IDLE:{
				printf("Idle..\r\n");
				ret = OTA_EX_OK;
			}
			break;

			case OTA_STATE_START:{
				OTA_COMMAND_ *cmd = (OTA_COMMAND_*)buf;
				if( cmd->packet_type == OTA_PACKET_TYPE_CMD ){
					if( cmd->cmd == OTA_CMD_START ){
						printf("Starting..\r\n");
						ota_state = OTA_STATE_HEADER;
						ret = OTA_EX_OK;
					}
				}
			}
			break;

			case OTA_STATE_HEADER:{
				OTA_HEADER_ *header = (OTA_HEADER_*)buf;
				if( header->packet_type == OTA_PACKET_TYPE_HEADER ){
					ota_fw_total_size = header->meta_data.package_size;
					ota_fw_crc = header->meta_data.package_crc;
					printf("Application Size = %ld\r\n", ota_fw_total_size);
					ota_state = OTA_STATE_DATA;
					ret = OTA_EX_OK;
				}
			}
			break;

			case OTA_STATE_DATA:{
				OTA_DATA_ *data = (OTA_DATA_*)buf;
				uint16_t data_len = data->data_len;
				HAL_StatusTypeDef ex;
				if( data->packet_type == OTA_PACKET_TYPE_DATA ){
					ex = Write_Data_To_Flash( buf+4, data_len, ( ota_fw_received_size == 0) );
					if( ex == HAL_OK ){
						printf("(%ld/%ld)\r\n", ota_fw_received_size/OTA_DATA_MAX_SIZE, ota_fw_total_size/OTA_DATA_MAX_SIZE);
						if( ota_fw_received_size >= ota_fw_total_size ){
							ota_state = OTA_STATE_END;
						}
						ret = OTA_EX_OK;
					}
				}
			}
			break;

			case OTA_STATE_END:{
				OTA_COMMAND_ *cmd = (OTA_COMMAND_*)buf;
				if( cmd->packet_type == OTA_PACKET_TYPE_CMD ){
					if( cmd->cmd == OTA_CMD_END ){
						printf("Finishing..\r\n");
						ota_state = OTA_STATE_IDLE;
						ret = OTA_EX_OK;
					}
				}
			}
			break;

			default:{
				ret = OTA_EX_ERR;
			}
			break;
		};
	}while( false );

	return ret;
}

/**
 * @brief Receives one OTA packet frame from UART.
 *
 * Reads an OTA frame in this order:
 * SOF (1) -> packet_type (1) -> data_len (2) -> payload (N) -> CRC (4) -> EOF (1).
 *
 * @param buf Destination buffer to store the received frame.
 * @param max_len Maximum number of bytes that can be stored in @p buf.
 *
 * @retval 0    Reception failed, frame markers invalid, or size overflow.
 * @retval >0   Total number of bytes received (full frame length).
 */
static uint16_t Receive_Chunk( uint8_t *buf, uint16_t max_len )
{
	int16_t  ret;
	uint16_t index     = 0u;
	uint16_t data_len;

	do{
		ret = HAL_UART_Receive( &huart3, &buf[index], 1, HAL_MAX_DELAY );
		if( ret != HAL_OK ){
			break;
		}
		if( buf[index++] != OTA_SOF ){
			ret = OTA_EX_ERR;
			break;
		}

		ret = HAL_UART_Receive( &huart3, &buf[index++], 1, HAL_MAX_DELAY );
		if( ret != HAL_OK )
		{
			break;
		}

		ret = HAL_UART_Receive( &huart3, &buf[index], 2, HAL_MAX_DELAY );
		if( ret != HAL_OK ){
			break;
		}
		data_len = *(uint16_t *)&buf[index];
		index += 2u;

		for( uint16_t i = 0u; i < data_len; i++ ){
			ret = HAL_UART_Receive( &huart3, &buf[index++], 1, HAL_MAX_DELAY );
			if( ret != HAL_OK ){
				break;
			}
		}

		//Dummy CRC.
		ret = HAL_UART_Receive( &huart3, &buf[index], 4, HAL_MAX_DELAY );
		if( ret != HAL_OK ){
			break;
		}
		index += 4u;

		ret = HAL_UART_Receive( &huart3, &buf[index], 1, HAL_MAX_DELAY );
		if( ret != HAL_OK ){
			break;
		}
		if( buf[index++] != OTA_EOF ){
			ret = OTA_EX_ERR;
			break;
		}
	}while( false );

	if( ret != HAL_OK ){
		index = 0u;
	}
	if( max_len < index ){
		printf("Additional Data Received!\nExpected=> %d\nReceived=> %d\r\n", max_len, index );
    index = 0u;
	}
	return index;
}

/**
 * @brief Sends an OTA response packet over UART.
 *
 * Builds and transmits an OTA response frame containing ACK/NACK status.
 *
 * @param type Response status byte.
 *             Use @ref OTA_ACK for success or @ref OTA_NACK for failure.
 *
 * @retval None
 */
static void Send_Resp( uint8_t type )
{
	OTA_RESP_ rsp =
	{
			.sof         = OTA_SOF,
			.packet_type = OTA_PACKET_TYPE_RESPONSE,
			.data_len    = 1u,
			.status      = type,
			.crc         = 0u,
			.eof         = OTA_EOF
	};

	HAL_UART_Transmit(&huart3, (uint8_t *)&rsp, sizeof(OTA_RESP_), HAL_MAX_DELAY);
}

/**
 * @brief Writes a firmware data chunk into application Flash.
 *
 * Unlocks Flash, optionally erases the application area on the first block,
 * then programs @p data byte-by-byte at (APP_START + ota_fw_received_size).
 * Updates @c ota_fw_received_size as bytes are written, then locks Flash.
 *
 * @param data Pointer to firmware payload bytes.
 * @param data_len Number of payload bytes to write.
 * @param is_first_block true to erase Flash before writing the first chunk.
 *
 * @retval HAL_OK       Flash operation completed successfully.
 * @retval HAL_ERROR    Flash operation failed.
 * @retval HAL_BUSY     Flash peripheral busy.
 * @retval HAL_TIMEOUT  Operation timed out.
 */
static HAL_StatusTypeDef Write_Data_To_Flash( uint8_t *data, uint16_t data_len, bool is_first_block )
{
	HAL_StatusTypeDef ret;

	do{
		ret = HAL_FLASH_Unlock();
		if( ret != HAL_OK ){
			break;
		}
		if( is_first_block ){
			printf("Erasing Flash..\r\n");
			FLASH_EraseInitTypeDef EraseInitStruct;
			uint32_t SectorError;
			EraseInitStruct.TypeErase     = FLASH_TYPEERASE_SECTORS;
			EraseInitStruct.Sector        = FLASH_SECTOR_5;
			EraseInitStruct.NbSectors     = 2;
			EraseInitStruct.VoltageRange  = FLASH_VOLTAGE_RANGE_3;
			ret = HAL_FLASHEx_Erase( &EraseInitStruct, &SectorError );
			if( ret != HAL_OK ){
				break;
			}
		}

		for(int i = 0; i < data_len; i++ ){
			ret = HAL_FLASH_Program( FLASH_TYPEPROGRAM_BYTE, ( APP_START + ota_fw_received_size ), data[i]);
			if( ret == HAL_OK ){
				ota_fw_received_size += 1;
			}
			else{
				printf("Flash Error!\r\n");
				break;
			}
		}
		if( ret != HAL_OK ){
			break;
		}
		ret = HAL_FLASH_Lock();
		if( ret != HAL_OK ){
			break;
		}
	}while( false );

  return ret;
}
