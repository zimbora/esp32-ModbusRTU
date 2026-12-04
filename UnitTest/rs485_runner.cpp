#include "./tmp/modbus-rtu.h"
#include <cassert>

int main() {
  init_program();
  HardwareSerial serial;
  RS485Comm comm;
  comm.setup(&serial, 1, 2, 3);
  comm.begin(1, 9600, SERIAL_8N1);

  uint32_t start = millis() + 5;
  for (int i = 0; i < 20; ++i)
    serial.incoming.push_back({start + (uint32_t)i, (uint8_t)i});
  uint8_t bytes[21] = {};
  bytes[20] = 0xA5;
  assert(comm.read(bytes, 20) == 20);
  for (int i = 0; i < 20; ++i) assert(bytes[i] == i);
  assert(bytes[20] == 0xA5);

  serial.incoming.clear();
  serial.next = 0;
  start = millis() + 5;
  for (int i = 0; i < 20; ++i)
    serial.incoming.push_back({start, (uint8_t)i});
  bytes[4] = 0xA5;
  assert(comm.read(bytes, 4) == 0);
  assert(bytes[4] == 0xA5 && serial.next == serial.incoming.size());

  serial.incoming.clear();
  serial.next = 0;
  start = millis() + 10;
  uint8_t response[] = {1, 3, 4, 1, 2, 3, 4, 0, 0};
  uint16_t crc = ModbusRTU::crc(response, 7);
  response[7] = crc;
  response[8] = crc >> 8;
  for (unsigned i = 0; i < sizeof(response); ++i)
    serial.incoming.push_back({start + i, response[i]});
  ModbusRTU::setup(&serial, 1, 2, 3);
  ModbusRTU::begin(1, 9600, SERIAL_8N1);
  uint8_t payload[4];
  uint16_t size = sizeof(payload);
  assert(ModbusRTU::rs485_read(1, 3, 0x1234, 0x0102, payload, &size) == 0);
  assert(size == 4 && memcmp(payload, response + 3, 4) == 0);
  assert(serial.written.size() == 8);
  assert(serial.written[2] == 0x12 && serial.written[3] == 0x34);
  assert(serial.written[4] == 1 && serial.written[5] == 2);

  uint8_t short_write[] = {2, 0, 1};
  size = sizeof(short_write);
  assert(ModbusRTU::rs485_write(1, 16, 0, 1, short_write, &size) == ERROR_MODBUS_NES);
  assert(size == sizeof(short_write) && serial.written.size() == 8);

  serial.incoming.clear();
  serial.next = 0;
  assert(comm.read(bytes, sizeof(bytes)) == 0);
  return 0;
}
