# ESP-IDF component build file for the SparkFun Iridium 9604 library.
# (The Arduino IDE ignores this file. The library builds as an Arduino Library too.)
#
# Native ESP-IDF builds use the ESP-IDF bus back end: src/sfe_bus_esp_idf.cpp
# If arduino-esp32 is also used as an ESP-IDF component, ARDUINO is defined and the Arduino back end is used instead.

set(requires esp_driver_uart esp_driver_gpio esp_timer)

# If arduino-esp32 is part of this build ("Arduino as an ESP-IDF component"), depend on it so that Arduino.h is available
idf_build_get_property(build_components BUILD_COMPONENTS)
foreach(arduino_component arduino arduino-esp32 espressif__arduino-esp32)
    if(arduino_component IN_LIST build_components)
        list(APPEND requires ${arduino_component})
    endif()
endforeach()

idf_component_register(
    SRCS "src/Iridium_9604.cpp"
         "src/Iridium_9604_General.cpp"
         "src/Iridium_9604_Network.cpp"
         "src/Iridium_9604_SMS.cpp"
         "src/Iridium_9604_Sockets.cpp"
         "src/Iridium_9604_Internet.cpp"
         "src/Iridium_9604_GNSS.cpp"
         "src/Iridium_9604_FileSystem.cpp"
         "src/Iridium_9604_Satellite.cpp"
         "src/sfe_debug.cpp"
         "src/sfe_bus.cpp"
         "src/sfe_bus_esp_idf.cpp"
    INCLUDE_DIRS "src"
    REQUIRES ${requires})
