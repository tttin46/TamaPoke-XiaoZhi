cmake_minimum_required(VERSION 3.16)

# Serial = cổng USB của chip (USB-Serial/JTAG, hiện ra là COMx / ttyACM0),
# giống "USB CDC On Boot: Enabled" của bản Arduino gốc.
add_compile_definitions(ARDUINO_USB_MODE=1 ARDUINO_USB_CDC_ON_BOOT=1)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(tamapoke_xiaozhi)
