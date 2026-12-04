
#include "rs485.h"

HardwareSerial* rs485;

int8_t TX_GPIO = -1;
int8_t RX_GPIO = -1;
int8_t RTS_GPIO = -1;
bool RTS_LOGIC = RTS_NORMAL; // RTS_NORMAL - set RTS high before write; RTS_INVERTED - set RTS low before write
//bool RTS_LOGIC = RTS_INVERTED; // RTS_NORMAL - set RTS high before write; RTS_INVERTED - set RTS low before write
int8_t mode = 0;
int8_t retries = 0;
uint32_t baudrate = 0;
uint32_t config = 0;

void RS485Comm::setup(HardwareSerial* serial, uint8_t rx_pin, uint8_t tx_pin, uint8_t rts_pin){

  rs485 = serial;
  RX_GPIO = rx_pin;
  TX_GPIO = tx_pin;
  RTS_GPIO = rts_pin;
}

void RS485Comm::setup(HardwareSerial* serial, uint8_t rx_pin, uint8_t tx_pin, uint8_t rts_pin, bool logic){

  rs485 = serial;
  RX_GPIO = rx_pin;
  TX_GPIO = tx_pin;
  RTS_GPIO = rts_pin;
  RTS_LOGIC = logic;
}

void RS485Comm::begin(int8_t mode_, uint32_t baudrate_, uint32_t config_, uint8_t retries_) {

  mode = mode_;
  retries = retries_;
  baudrate = baudrate_;
  config = config_;

	if (mode != 1 && mode != 2) return;

	rs485->begin(baudrate,config,RX_GPIO,TX_GPIO);

	//pinMode(HARDWARE_RS485_PIN, OUTPUT);
	//digitalWrite(HARDWARE_RS485_PIN, RTS_LOGIC ? 0 : 1);
  pinMode(RTS_GPIO, OUTPUT);
	digitalWrite(RTS_GPIO, RTS_LOGIC ? LOW : HIGH);
}

void RS485Comm::change_config(int8_t mode_, uint32_t baudrate_, uint32_t config_, uint8_t retries_) {

  mode = mode_;
  retries = retries_;
  baudrate = baudrate_;
  config = config_;

	if (mode != 1 && mode != 2) return;

	rs485->begin(baudrate,config,RX_GPIO,TX_GPIO);
}

void RS485Comm::write(uint8_t data[], uint16_t len) {
	if (!mode) return;

	digitalWrite(RTS_GPIO, RTS_LOGIC ? HIGH : LOW);

	delay(1);

	rs485->flush();
	rs485->write(data, len);
	rs485->flush();

	delay(1);
	digitalWrite(RTS_GPIO, RTS_LOGIC ? LOW : HIGH);

}

// works as slave and master for now
uint16_t RS485Comm::read(uint8_t data[], uint16_t len) {
	if (!mode) return 0;

  const uint32_t first_byte_timeout = 15UL * HARDWARE_RS485_READ_WAIT;
  const uint32_t frame_gap = baudrate > 19200 ? 2 :
      (baudrate ? (38500UL + baudrate - 1) / baudrate : 2);
  uint32_t last_byte = millis();
  uint32_t overflow_start = 0;
  uint16_t count = 0;
  bool received = false;
  bool overflow = false;

  while (true) {
    while (rs485->available()) {
      int value = rs485->read();
      if (value < 0) break;
      last_byte = millis();
      received = true;
      if (count < len) {
        data[count++] = (uint8_t)value;
      } else if (!overflow) {
        overflow = true;
        overflow_start = last_byte;
      }
      if (overflow && (uint32_t)(millis() - overflow_start) >= first_byte_timeout)
        return 0;
    }
    if ((uint32_t)(millis() - last_byte) >= (received ? frame_gap : first_byte_timeout))
      return overflow ? 0 : count;
    if (overflow && (uint32_t)(millis() - overflow_start) >= first_byte_timeout)
      return 0;
    delay(1);
  }

}

uint8_t RS485Comm::read_master(uint8_t data[], uint8_t len) {
	if (!mode) return 0;

	uint8_t n = 0;
	uint8_t e = 0;

	for (int i = 0; i < len; i++) {
		int r = -1;
		if(rs485->available())
			r = rs485->read();
		if (r == -1) {
			if (++e >= 5) return n;
		} else {
			e = 0;
			data[n++] = r;

			if (n >= len) return n;
		}
	}

	return n;
}

int RS485Comm::read_byte() {
	uint8_t tries = retries;

	while (!rs485->available()) {
		if (tries == 0) return -1;
		delay(HARDWARE_RS485_READ_WAIT);

		--tries;
	}

	return rs485->read();
}
