#ifndef MCP2515_DRIVER_H
#define MCP2515_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

class Mcp2515Driver
{
public:
    explicit Mcp2515Driver( uint8_t csPin );

    /* Initialize MCP2515 for CAN Classic 500 kbps (clockMhz = 8 or 16) */
    bool begin500kbps( uint8_t clockMhz );

    /* Transmit a Standard 11-bit CAN frame (returns true if queued in TXB0..2) */
    bool sendStdFrame( uint32_t stdId, const uint8_t data[8], uint8_t dlc = 8U );

    /* Poll RXB0/RXB1 and read one Standard 11-bit CAN frame if available */
    bool readStdFrame( uint32_t *outId, uint8_t outData[8], uint8_t *outDlc );

    /* Read EFLG error flags register (returns non-zero if Bus-Off / Error-Passive / RX overflow) */
    uint8_t readErrorFlags( void );

    /* Clear RX overflow error flags in EFLG */
    void clearRxOverflow( void );

private:
    uint8_t m_csPin;

    void reset( void );
    uint8_t readRegister( uint8_t addr );
    void writeRegister( uint8_t addr, uint8_t value );
    void bitModify( uint8_t addr, uint8_t mask, uint8_t value );
    uint8_t readStatus( void );
    bool setMode( uint8_t modeBits );
    void loadTxBuffer( uint8_t txCtrlAddr, uint8_t rtsCmd, uint32_t stdId, const uint8_t data[8], uint8_t dlc );
    void readRxBuffer( uint8_t rxBaseAddr, uint8_t intFlagMask, uint32_t *outId, uint8_t outData[8], uint8_t *outDlc );
};

#endif /* MCP2515_DRIVER_H */
