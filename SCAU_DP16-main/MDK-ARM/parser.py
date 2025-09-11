from intelhex import IntelHex


def stm32f0_crc32(data: bytes) -> int:
    poly = 0x04C11DB7
    crc = 0xFFFFFFFF  # valore iniziale come nel CRC hardware STM32F0

    i = 0
    while i<len(data):
        word = (data[i+0] << 0)|(data[i+1] << 8)|(data[i+2] << 16)|(data[i+3] << 24) 
        crc ^= word
        for _ in range(32):
            if (crc & 0x80000000):
                crc = (crc << 1) ^ poly
            else:
                crc <<= 1
            crc &= 0xFFFFFFFF  # mantieni 32 bit

        i = i+4

    return crc  # nessun XOR finale



def main ():

    FLASH_START = 0x08000C00
    HEX_FILENAME = 'SCAU_DP16/SCAU_DP16.hex'

    # Creare un oggetto IntelHex vuoto
    hex_file = IntelHex(HEX_FILENAME)
    # Ottieni il range di indirizzi disponibili
    start_addr = FLASH_START + 0x10

    end_addr =  (hex_file.maxaddr()+1)

    data_buffer = []
    for address in range (start_addr, end_addr):
        data_buffer.append (hex_file[address])

    crc = stm32f0_crc32 (data_buffer)
    print (f"CRC: 0x{crc:08X}")
    print (f"Start Address: 0x{start_addr:08X}")
    print (f"End Address: 0x{end_addr:08X}")

    #scrivere CRC e l'end byte al posto giusto
    bytes_le = [
        (end_addr >> 0) & 0xFF,
        (end_addr >> 8) & 0xFF,
        (end_addr >> 16) & 0xFF,
        (end_addr >> 24) & 0xFF,

        (crc >> 0) & 0xFF,
        (crc >> 8) & 0xFF,
        (crc >> 16) & 0xFF,
        (crc >> 24) & 0xFF,

        0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF,
    ]

    # Assegna i byte all'indirizzo e successivi
    for i, data_byte in enumerate(bytes_le):
        hex_file[FLASH_START + i] = data_byte

    hex_file.write_hex_file(HEX_FILENAME)
    


main()