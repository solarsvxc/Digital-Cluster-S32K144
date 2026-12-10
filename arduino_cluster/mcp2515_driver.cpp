#include "mcp2515_driver.h"

#ifdef ARDUINO
#include <Arduino.h>
#include <SPI.h>

namespace {

/* MCP2515 SPI Instructions */
constexpr uint8_t CMD_RESET       = 0xC0U;
constexpr uint8_t CMD_READ        = 0x03U;
constexpr uint8_t CMD_WRITE       = 0x02U;
constexpr uint8_t CMD_BIT_MODIFY  = 0x05U;
constexpr uint8_t CMD_READ_STATUS = 0xA0U;
constexpr uint8_t CMD_RTS_TX0     = 0x81U;
constexpr uint8_t CMD_RTS_TX1     = 0x82U;
constexpr uint8_t CMD_RTS_TX2     = 0x84U;

/* MCP2515 Registers */
constexpr uint8_t REG_CANSTAT     = 0x0EU;
constexpr uint8_t REG_CANCTRL     = 0x0FU;
constexpr uint8_t REG_CNF3        = 0x28U;
constexpr uint8_t REG_CNF2        = 0x29U;
constexpr uint8_t REG_CNF1        = 0x2AU;
constexpr uint8_t REG_CANINTE     = 0x2BU;
constexpr uint8_t REG_CANINTF     = 0x2CU;
constexpr uint8_t REG_EFLG        = 0x2DU;

constexpr uint8_t REG_TXB0CTRL    = 0x30U;
constexpr uint8_t REG_TXB1CTRL    = 0x40U;
constexpr uint8_t REG_TXB2CTRL    = 0x50U;
constexpr uint8_t REG_RXB0CTRL    = 0x60U;
constexpr uint8_t REG_RXB1CTRL    = 0x70U;

/* Operating Modes (CANCTRL / CANSTAT bits [7:5]) */
constexpr uint8_t MODE_MASK       = 0xE0U;
constexpr uint8_t MODE_NORMAL     = 0x00U;
constexpr uint8_t MODE_CONFIG     = 0x80U;

/* Status / Control Bits */
constexpr uint8_t TXB_TXREQ_BIT   = 0x08U;
constexpr uint8_t RX0IF_BIT       = 0x01U;
constexpr uint8_t RX1IF_BIT       = 0x02U;
constexpr uint8_t EFLG_RXOVR_MASK = 0xC0U; /* RX0OVR | RX1OVR */

/* SPI settings: 4 MHz is well within MCP2515 10 MHz limit & Mega 2560 16 MHz clock */
const SPISettings kSpiSettings( 4000000UL, MSBFIRST, SPI_MODE0 );

} // namespace

Mcp2515Driver::Mcp2515Driver( uint8_t csPin )
    : m_csPin( csPin )
{
}

void Mcp2515Driver::reset( void )
{
    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_RESET );
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();
    delay( 10 );
}

uint8_t Mcp2515Driver::readRegister( uint8_t addr )
{
    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_READ );
    SPI.transfer( addr );
    uint8_t val = SPI.transfer( 0x00U );
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();
    return val;
}

void Mcp2515Driver::writeRegister( uint8_t addr, uint8_t value )
{
    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_WRITE );
    SPI.transfer( addr );
    SPI.transfer( value );
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();
}

void Mcp2515Driver::bitModify( uint8_t addr, uint8_t mask, uint8_t value )
{
    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_BIT_MODIFY );
    SPI.transfer( addr );
    SPI.transfer( mask );
    SPI.transfer( value );
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();
}

uint8_t Mcp2515Driver::readStatus( void )
{
    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_READ_STATUS );
    uint8_t st = SPI.transfer( 0x00U );
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();
    return st;
}

bool Mcp2515Driver::setMode( uint8_t modeBits )
{
    bitModify( REG_CANCTRL, MODE_MASK, modeBits );
    uint32_t start = millis();
    while( ( millis() - start ) < 50UL )
    {
        if( ( readRegister( REG_CANSTAT ) & MODE_MASK ) == modeBits )
        {
            return true;
        }
    }
    return false;
}

bool Mcp2515Driver::begin500kbps( uint8_t clockMhz )
{
    pinMode( m_csPin, OUTPUT );
    digitalWrite( m_csPin, HIGH );
    SPI.begin();

    reset();

    if( !setMode( MODE_CONFIG ) )
    {
        return false;
    }

    /* Bit timing for 500 kbps (75% sample point):
     * - 8 MHz:  BRP=0 (TQ=250 ns), 8 TQ = 1 Sync + 2 Prop + 3 PS1 + 2 PS2
     * - 16 MHz: BRP=0 (TQ=125 ns), 16 TQ = 1 Sync + 5 Prop + 6 PS1 + 4 PS2
     */
    if( clockMhz == 16U )
    {
        writeRegister( REG_CNF1, 0x00U );
        writeRegister( REG_CNF2, 0xACU );
        writeRegister( REG_CNF3, 0x03U );
    }
    else
    {
        writeRegister( REG_CNF1, 0x00U );
        writeRegister( REG_CNF2, 0x91U );
        writeRegister( REG_CNF3, 0x01U );
    }

    /* Receive all valid frames into RXB0 (with rollover to RXB1) & RXB1 */
    writeRegister( REG_RXB0CTRL, 0x64U ); /* RXM=11 (any), BUKT=1 (rollover) */
    writeRegister( REG_RXB1CTRL, 0x60U ); /* RXM=11 (any) */

    /* Enable RX0/RX1 interrupt flags (drives INT pin LOW on RX) */
    writeRegister( REG_CANINTF, 0x00U );
    writeRegister( REG_CANINTE, ( uint8_t ) ( RX0IF_BIT | RX1IF_BIT ) );

    return setMode( MODE_NORMAL );
}

void Mcp2515Driver::loadTxBuffer( uint8_t txCtrlAddr,
                                  uint8_t rtsCmd,
                                  uint32_t stdId,
                                  const uint8_t data[8],
                                  uint8_t dlc )
{
    uint8_t clampedDlc = ( dlc > 8U ) ? 8U : dlc;
    uint8_t sidh       = ( uint8_t ) ( ( stdId >> 3U ) & 0xFFU );
    uint8_t sidl       = ( uint8_t ) ( ( stdId & 0x07U ) << 5U );

    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_WRITE );
    SPI.transfer( ( uint8_t ) ( txCtrlAddr + 1U ) ); /* TXBnSIDH */
    SPI.transfer( sidh );
    SPI.transfer( sidl );
    SPI.transfer( 0x00U ); /* EID8 */
    SPI.transfer( 0x00U ); /* EID0 */
    SPI.transfer( clampedDlc );
    for( uint8_t i = 0U; i < clampedDlc; i++ )
    {
        SPI.transfer( data[i] );
    }
    digitalWrite( m_csPin, HIGH );

    /* Request-to-Send */
    digitalWrite( m_csPin, LOW );
    SPI.transfer( rtsCmd );
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();
}

bool Mcp2515Driver::sendStdFrame( uint32_t stdId, const uint8_t data[8], uint8_t dlc )
{
    if( data == nullptr )
    {
        return false;
    }

    if( ( readRegister( REG_TXB0CTRL ) & TXB_TXREQ_BIT ) == 0U )
    {
        loadTxBuffer( REG_TXB0CTRL, CMD_RTS_TX0, stdId, data, dlc );
        return true;
    }
    if( ( readRegister( REG_TXB1CTRL ) & TXB_TXREQ_BIT ) == 0U )
    {
        loadTxBuffer( REG_TXB1CTRL, CMD_RTS_TX1, stdId, data, dlc );
        return true;
    }
    if( ( readRegister( REG_TXB2CTRL ) & TXB_TXREQ_BIT ) == 0U )
    {
        loadTxBuffer( REG_TXB2CTRL, CMD_RTS_TX2, stdId, data, dlc );
        return true;
    }

    return false;
}

void Mcp2515Driver::readRxBuffer( uint8_t rxBaseAddr,
                                  uint8_t intFlagMask,
                                  uint32_t *outId,
                                  uint8_t outData[8],
                                  uint8_t *outDlc )
{
    SPI.beginTransaction( kSpiSettings );
    digitalWrite( m_csPin, LOW );
    SPI.transfer( CMD_READ );
    SPI.transfer( ( uint8_t ) ( rxBaseAddr + 1U ) ); /* RXBnSIDH */
    uint8_t sidh = SPI.transfer( 0x00U );
    uint8_t sidl = SPI.transfer( 0x00U );
    ( void ) SPI.transfer( 0x00U ); /* EID8 */
    ( void ) SPI.transfer( 0x00U ); /* EID0 */
    uint8_t dlc  = ( uint8_t ) ( SPI.transfer( 0x00U ) & 0x0FU );
    if( dlc > 8U )
    {
        dlc = 8U;
    }
    for( uint8_t i = 0U; i < dlc; i++ )
    {
        outData[i] = SPI.transfer( 0x00U );
    }
    for( uint8_t i = dlc; i < 8U; i++ )
    {
        outData[i] = 0U;
    }
    digitalWrite( m_csPin, HIGH );
    SPI.endTransaction();

    *outId  = ( ( uint32_t ) sidh << 3U ) | ( ( uint32_t ) sidl >> 5U );
    *outDlc = dlc;

    bitModify( REG_CANINTF, intFlagMask, 0x00U );
}

bool Mcp2515Driver::readStdFrame( uint32_t *outId, uint8_t outData[8], uint8_t *outDlc )
{
    if( ( outId == nullptr ) || ( outData == nullptr ) || ( outDlc == nullptr ) )
    {
        return false;
    }

    uint8_t status = readStatus();
    if( ( status & RX0IF_BIT ) != 0U )
    {
        readRxBuffer( REG_RXB0CTRL, RX0IF_BIT, outId, outData, outDlc );
        return true;
    }
    if( ( status & RX1IF_BIT ) != 0U )
    {
        readRxBuffer( REG_RXB1CTRL, RX1IF_BIT, outId, outData, outDlc );
        return true;
    }

    return false;
}

uint8_t Mcp2515Driver::readErrorFlags( void )
{
    return readRegister( REG_EFLG );
}

void Mcp2515Driver::clearRxOverflow( void )
{
    bitModify( REG_EFLG, EFLG_RXOVR_MASK, 0x00U );
}

#endif /* ARDUINO */
