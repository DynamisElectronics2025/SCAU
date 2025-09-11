

#ifndef BOOTLOADER_h
#define BOOTLOADER_h


#include "main.h"


#define BOOTLOADER_OPCODE_ADRESS			0x200000C0
#define BOOT_OPCODE_REQUEST_FLASH			0x1234

typedef struct __attribute__((__packed__))
{
	uint8_t command;
	uint16_t bootloader_id;
	uint32_t address;
}bootloader_payload_t;



typedef enum
{
	COMMAND_UNDEFINED = 0,
	COMMAND_SHUTOFF,
	COMMAND_BOOTLOADER_ID,
	COMMAND_UP,
	COMMAND_INIT,
	COMMAND_EXIT,
	COMMAND_ACK,
	COMMAND_NACK,
	COMMAND_SET_ADDRESS,
	COMMAND_ERASE,
	COMMAND_READ_DATA,
	COMMAND_REBOOT
}BootloaderCommand;


__attribute__((noreturn)) void launch_bootloader (void);
void bootloader_handle_command (bootloader_payload_t* payload);
void send_bootloader_id (void);


#endif //BOOTLOADER_h


