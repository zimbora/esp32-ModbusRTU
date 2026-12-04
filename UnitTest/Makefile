

# additional flags
CXXFLAGS += -std=c++11

MACROS = -DDEBUG
#MACROS += -DDEBUG_LOG

all: modbusrtu

modbusrtu: init cp_mobusrtu make_alarm run clean

init:
	mkdir ./tmp
	cp ./Arduino.h	 ./tmp/
	cp ./Arduino.cpp ./tmp/

cp_mobusrtu:
	cp ../src/modbus-rtu.h ./tmp/
	cp ../src/modbus-rtu.cpp ./tmp/
	cp ../src/rs485.h ./tmp/
	cp ../src/rs485.cpp ./tmp/

make_alarm:
	@echo "Compiling.."
	clang++ $(CXXFLAGS) -DUNITTEST -DALARMTEST $(MACROS) modbusrtu_runner.cpp ./tmp/Arduino.cpp ./tmp/modbus-rtu.cpp
	clang++ $(CXXFLAGS) rs485_runner.cpp ./tmp/Arduino.cpp ./tmp/rs485.cpp ./tmp/modbus-rtu.cpp -o rs485.out

run:
	@echo "Running test.."
	./a.out
	./rs485.out

clean:
	@echo "Cleaning up"
	rm -rf ./tmp
	rm -f *.out
