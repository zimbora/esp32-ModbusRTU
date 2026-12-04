#include "modbus-rtu.h"

#ifndef UNITTEST
RS485Comm rs485comm;
#endif

#define MAX_BUFFER_SIZE 256

String error_msg = "";

void ModbusRTU::setup(HardwareSerial* serial, uint8_t rx, uint8_t tx, uint8_t rts){
	#ifndef UNITTEST
	rs485comm.setup(serial, rx, tx, rts);
	#endif
}

void ModbusRTU::begin(int8_t mode_, uint32_t baudrate_, uint32_t config_, uint8_t retries_){
	#ifndef UNITTEST
	rs485comm.begin( mode_, baudrate_, config_, retries_);
	#endif
}

void ModbusRTU::change_config(int8_t mode_, uint32_t baudrate_, uint32_t config_, uint8_t retries_){
	#ifndef UNITTEST
	rs485comm.change_config( mode_, baudrate_, config_, retries_);
	#endif
}

#ifdef UNITTEST
uint8_t response[MAX_BUFFER_SIZE];
uint16_t len_response = 0;
bool ModbusRTU::rs485_set_response(uint8_t* data, uint16_t size){
	if(size > MAX_BUFFER_SIZE - 2)
		return false;

	uint16_t crc_ = crc(data,size);
	len_response = size+2;
	memcpy(response,data,size);
	response[size] = (uint8_t)crc_;
	response[size+1] = crc_>>8;
	return true;
}
#endif

uint8_t ModbusRTU::rs485_read(uint8_t unit_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint16_t* size){

	uint16_t buffer_size = *size;
	uint8_t frame[MAX_BUFFER_SIZE];
	uint16_t frame_size = sizeof(frame);

  if(fc < 1 || fc > 4 || !ModbusRTU::encode(unit_id,fc,address,len,(uint8_t*)nullptr,frame, &frame_size)){
		#ifndef UNITTEST
		#ifdef WARNING_LOG
    Serial.println("Failed enconding modbus..");
		#endif
		#else
		std::cout << "Failed enconding modbus.." << std::endl;
		#endif
    return ERROR_MODBUS_ENC;
  }

  #ifdef DEBUG_LOG
	log_hex(">>",frame,frame_size);
  #endif
	#ifndef UNITTEST
  rs485comm.write(frame,frame_size);
  len = rs485comm.read(frame,sizeof(frame));
	#else
		// fill buffer
		if(len_response <= sizeof(frame)){
			len = len_response;
			memcpy(frame,response,len_response);
		}else len = 0;
	#endif
  #ifdef DEBUG_LOG
	log_hex("<<",frame,len);
  #endif
  if(len == 0){
		#ifndef UNITTEST
		#ifdef WARNING_LOG
    Serial.println("No data returned from slave..");
		#endif
		#else
		std::cout << "No data returned from slave.." << std::endl;
		#endif
    return ERROR_MODBUS_GW_NO_RSP; // GW target device failed to respond
  }

  if(ModbusRTU::valid(frame,len)){
    modbus_rtu rtu;
    #ifdef HIGH_DEBUG_LOG
    log("response valid");
    #endif
    if(ModbusRTU::decode(frame,len,&rtu)){
      #ifdef HIGH_DEBUG_LOG
      log("rtu.slave_id: ",rtu.slave_id);
      log("rtu.fc: ",rtu.fc);
      log("rtu.len: ",rtu.len);
      #endif
      if(rtu.fc >= 0x80)
        return rtu.len;
      else{
        if(rtu.len <= buffer_size){
          if (rtu.len) memcpy(data,rtu.data,rtu.len);
          #ifdef HIGH_DEBUG_LOG
          log_hex("data: ",data,rtu.len);
          #endif
          *size = rtu.len;
          return 0;
        }
        else
          return ERROR_MODBUS_NES; // change this error - log("data returned too big");
      }

    }else
      return ERROR_MODBUS_DEC; // change this error - log("error reading rs485 sensor");
  }else{
		#ifndef UNITTEST
		#ifdef WARNING_LOG
    Serial.println("Received frame is not valid..");
		Serial.println(ModbusRTU::getLastError());
		#endif
		#else
		std::cout << "Received frame is not valid.." << std::endl;
		std::cout << ModbusRTU::getLastError() << std::endl;
		#endif
    return ERROR_MODBUS_RFNV;  // change this error - log("error reading rs485 sensor");
  }

  return 0;
}

uint8_t ModbusRTU::rs485_write(uint8_t unit_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint16_t* size){

  if(*size < 1){
		#ifdef WARNING_LOG
	  log("no payload");
	  #endif
		return ERROR_MODBUS_ENC; // no payload
	}

  uint16_t payload_size = data[0];
  if((fc != 15 && fc != 16) ||
     (fc == 16 && (uint32_t)len * 2 != payload_size) ||
     (fc == 15 && ((uint32_t)len + 7) / 8 != payload_size) ||
     *size < payload_size + 1 || payload_size + 9 > MAX_BUFFER_SIZE){
		#ifdef WARNING_LOG
	  log("invalid frame");
	  #endif
		return ERROR_MODBUS_ENC; // invalid frame
	}
	if (*size < 4)
		return ERROR_MODBUS_NES;

  uint16_t buffer_size = *size;
  uint8_t frame[MAX_BUFFER_SIZE];
  payload_size = sizeof(frame);
  if(!ModbusRTU::encode(unit_id,fc,address,len,data,frame, &payload_size)){
		#ifdef WARNING_LOG
	  log("error decoding");
	  #endif
		return ERROR_MODBUS_ENC;
	}

	#ifdef DEBUG_LOG
  log_hex(">>",frame,payload_size);
  #endif
	#ifndef UNITTEST
  rs485comm.write(frame,payload_size);
	uint16_t response_size = rs485comm.read(frame,sizeof(frame));
	#else
	uint16_t response_size = 0;
	if(len_response <= sizeof(frame)){
		memcpy(frame,response,len_response);
		response_size = len_response;
	}
	#endif
  #ifdef DEBUG_LOG
  log_hex("<<",frame,response_size);
  #endif
  if(response_size == 0)
    return ERROR_MODBUS_GW_NO_RSP; // GW target device failed to respond

  if(ModbusRTU::valid(frame,response_size)){
    modbus_rtu rtu;
    #ifdef HIGH_DEBUG_LOG
    log("response valid");
    #endif
    if(ModbusRTU::decode(frame,response_size,&rtu)){
      #ifdef HIGH_DEBUG_LOG
      log("rtu.slave_id: ",rtu.slave_id);
      log("rtu.fc: ",rtu.fc);
      log("rtu.len: ",rtu.len);
      #endif
      if (rtu.slave_id != unit_id || (rtu.fc != fc && rtu.fc != (fc | 0x80)))
        return ERROR_MODBUS_RFNV;
      if(rtu.fc >= 0x80)
        return rtu.len;
      else{
        if (frame[2] != (uint8_t)(address >> 8) || frame[3] != (uint8_t)address ||
            frame[4] != (uint8_t)(len >> 8) || frame[5] != (uint8_t)len)
          return ERROR_MODBUS_RFNV;
        if(rtu.len <= buffer_size){
          memcpy(&data[0],&rtu.data[0],rtu.len);
          #ifdef HIGH_DEBUG_LOG
          log_hex("data: ",data,rtu.len);
          #endif
          *size = rtu.len;
          return 0;
        }
        else
          return ERROR_MODBUS_NES; // change this error - log("data returned too big");
      }
    }else
      return ERROR_MODBUS_DEC; // change this error - log("error reading rs485 sensor");
  }else
    return ERROR_MODBUS_RFNV;  // change this error - log("error reading rs485 sensor");

  return 0;
}

bool ModbusRTU::valid(uint8_t *data, uint16_t len) {
	if (len < 4) return false;

	uint16_t crc = ModbusRTU::crc(data, len - 2);

	return ( (((uint8_t) crc) == data[len - 2]) &&
	         (((uint8_t) (crc >> 8)) == data[len - 1]) );
}

bool ModbusRTU::decode(uint8_t *data, uint16_t len, modbus_rtu* rtu) {

	if (len < 5) return false;
	rtu->slave_id = data[0];
	rtu->fc = data[1];
	rtu->len = data[2];
	if(rtu->fc >= 0x80)
		return len == 5;
	if (rtu->fc == 15 || rtu->fc == 16) {
		if (len != 8) return false;
		rtu->len = 4;
		rtu->data = &data[2];
		rtu->crc = data[6] | (data[7] << 8);
		return true;
	}
	if(rtu->len != len-5){
		error_msg = "[decode] - not enough space to store frame";
	  return false;
	}

	rtu->crc          = data[3+rtu->len] | (data[3+rtu->len+1] << 8);
	rtu->data         = &data[3];

	return true;
}

bool ModbusRTU::encode(uint8_t slave_id, uint8_t fc, uint16_t address, uint16_t len, uint8_t* data, uint8_t *response, uint16_t* size) {

	if(*size < 8){
		error_msg = "[encode] - passed frame is too short";
		return false;
	}

	memset(&response[0],0,*size);
	response[0] = slave_id;
	response[1] = fc;
	response[2] = address>>8;
	response[3] = address;
	response[4] = len>>8;
	response[5] = len;

	uint16_t message_size = 6;
	if(fc == 15 || fc == 16){
		if (!data) return false;
		message_size += 1+data[0];
		if(*size < message_size + 2){
			error_msg = "[encode] - not enough space to store frame";
			return false;
		}

		memcpy(&response[6],data,data[0]+1);
	}


	uint16_t crc = ModbusRTU::crc(response, message_size);

	response[message_size] = (uint8_t) crc;
	response[message_size + 1] = (uint8_t) (crc >> 8);
	*size = message_size+2;

	return *size;
}

uint16_t ModbusRTU::encode(uint8_t *message, uint16_t message_size, uint8_t *response) {

	memcpy(message,response,message_size);

	uint16_t crc = ModbusRTU::crc(message, message_size);

	response[message_size] = (uint8_t) crc;
	response[message_size + 1] = (uint8_t) (crc >> 8);

	return 2 + message_size;
}

uint16_t ModbusRTU::crc(uint8_t *buf, uint16_t len) {
	uint16_t crc = 0xFFFF;

	for (int pos = 0; pos < len; pos++) {
		crc ^= (uint16_t) buf[pos];

		for (int i = 8; i != 0; i--) {
			if ((crc & 0x0001) != 0) {
				crc >>= 1;
				crc ^= 0xA001;
			} else {
				crc >>= 1;
			}
		}
	}

	return crc;
}

String ModbusRTU::getLastError(){
	String err_bck = error_msg;
	error_msg = "";
	return err_bck;
}
