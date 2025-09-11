
#include "bootloader.h"
#include "can_library.h"
#include <string.h>


// save request opcode to the start of SRAM
volatile uint32_t* g_opcode = (uint32_t*)0x200000C0;
volatile uint16_t* g_bootloader_id = (uint16_t*)0x200000C4;
volatile uint32_t* g_board_code = (uint32_t*)0x200000C8;

uint8_t sendBootlaoderIdFlag;
uint32_t sendBootloaderIDStime;


__attribute__((noreturn)) void launch_bootloader (void)
{		
	*g_opcode = BOOT_OPCODE_REQUEST_FLASH;
	NVIC_SystemReset ();
}


void bootloader_handle_command (bootloader_payload_t* payload)
{
    if (payload->command == COMMAND_INIT && payload->bootloader_id == (*g_bootloader_id))
    {
        launch_bootloader ();
    }

    else if (payload->command == COMMAND_BOOTLOADER_ID && payload->bootloader_id == 0x00)
    {
        sendBootlaoderIdFlag = 1;
        sendBootloaderIDStime = HAL_GetTick ();
    }
}


void send_bootloader_id (void)
{

    if (sendBootlaoderIdFlag == 0) return;

    uint32_t wait_time = (*g_bootloader_id) * 20;
    if (wait_time > 400) wait_time = 400;

    if ((HAL_GetTick () - sendBootloaderIDStime) >= wait_time)
    {
        sendBootlaoderIdFlag = 0;
        sendBootloaderIDStime = 0;
        bootloader_payload_t response = {
            .command = COMMAND_BOOTLOADER_ID,
            .bootloader_id = (*g_bootloader_id),
            .address = *g_board_code
        };
    
        CAN_TxPacket_t responsePacket;
        responsePacket.packetHeader.StdId = BOOTLOADER_COMMAND_ID;
        responsePacket.packetHeader.IDE = CAN_ID_STD;
        responsePacket.packetHeader.RTR = CAN_RTR_DATA;
        responsePacket.packetHeader.DLC = sizeof(bootloader_payload_t);
        responsePacket.packetHeader.TransmitGlobalTime = DISABLE;
    
        memcpy (responsePacket.packetData, (uint8_t*) &response, sizeof (response));
    
        CAN1_SendPacketPolling(responsePacket);
    }
}





