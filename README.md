# esp32-ModbusRTU

## Description
package to read and write on modbus rtu slaves using a serial connection.

## Implementation
This library is prepared to receive a decoded packet, calculate crc-16, build the frame, send, wait for response
and return data received.
In case of error, the error can be obtained calling getLastError method.

[static uint8_t rs485_read(uint8_t unit_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint16_t* size)](#RS485-read)

[static uint8_t rs485_write(uint8_t unit_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint16_t* size)](#RS485-write)

[static String getLastError()](#Get-error)

## Examples
  Run programs inside examples folder to check how it works
### demo
  Request data from slave

## Unit Test with clang
  >> chmod u+x make.sh

  >> ./make.sh

  If needed uncomment DEBUG FLAGS in Makefile

## TODO
  Allow configurations for serial port

## Limitations
The API is synchronous and blocks while polling for a response. It waits up to
750 ms for the first byte, then reads until an RTU inter-frame silence (about
3.5 character times, or 2 ms above 19200 baud). An oversized frame is discarded
and reported as no response. Each call sends one request; the `retries`
argument to `begin` and `change_config` does not retry transactions.

Read responses are limited by the caller's payload buffer and the 256-byte RTU
frame limit; the former eight-byte payload limit no longer applies. No external
logger or PlatformIO library is required. Logging is off by default; define
`WARNING_LOG`, `DEBUG_LOG`, or `HIGH_DEBUG_LOG` as compiler flags to enable
the corresponding Modbus diagnostics.

## Public Methods - Extension

### RS485 read

* @param unit_id - unit id
* @param fc - read function code (1–4)
* @param address
* @param len - number of coils/discrete inputs (1–2) or registers (3–4) to read
* @param data - pointer to received payload
* @param size - capacity of data in bytes; returns payload length on success
* @return error - 0 in case of no error

```
static uint8_t rs485_read(uint8_t unit_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint16_t* size)
```
#### Example
```
uint16_t size = 32;
uint8_t* data = (uint8_t*)malloc(size);
if(data != nullptr){
  uint8_t error = modbusrtu.rs485_read(1,3,0,2,data,&size);
}
free(data);
```

### RS485 write

* @param unit_id - unit id
* @param fc - function code 15 or 16
* @param address
* @param len - number of coils (15) or registers (16) to be written
* @param data - byte count followed by payload; receives the four-byte address and quantity acknowledgement on success
* @param size - capacity of data in bytes, at least four and large enough for byte count and payload; returns acknowledgement length on success
* @return error - 0 in case of no error

```
static uint8_t rs485_write(uint8_t unit_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint16_t* size)
```
#### Example
```
uint16_t size = 32;
uint8_t* data = (uint8_t*)malloc(size);
if(data != nullptr){
  data[0] = 4;
  data[1] = 0x00;
  data[2] = 0x00;
  data[3] = 0x00;
  data[4] = loop_counter++;
  uint8_t error = modbusrtu.rs485_write(1,16,0,2,data,&size);
}
free(data);
```

### Get error

* @return error in string format

```
static String getLastError()
```
#### Example
```
String error_msg = modbusrtu.getLastError();
if(error_msg != "")
  Serial.println("error msg: "+error_msg);
```
