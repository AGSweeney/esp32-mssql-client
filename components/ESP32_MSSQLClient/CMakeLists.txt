# tdslite is now in components directory
get_filename_component(COMPONENT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(TDSLITE_SRC_DIR "${COMPONENT_DIR}/tdslite/src")

# Get the current component source directory
get_filename_component(COMPONENT_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)

idf_component_register(
    SRCS "${COMPONENT_SRC_DIR}/ESP32_MSSQLClient.cpp"
    INCLUDE_DIRS 
        "${COMPONENT_SRC_DIR}"
        "${TDSLITE_SRC_DIR}"
    REQUIRES lwip esp_timer
    PRIV_REQUIRES freertos
)

