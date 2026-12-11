# TamaPoke cho OSTB Xiaozhi 3st.
#   game/  : mã nguồn game gốc (TamaPoke-main), chỉ sửa vài dòng đánh dấu [xiaozhi]
#   port/  : lớp phần cứng của board (màn, cảm ứng, pin, nút, chân cắm)
set(GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN_DIR})

file(GLOB GAME_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/game/*.cpp)
file(GLOB PORT_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/port/*.cpp)

idf_component_register(
    SRCS ${GAME_SRCS} ${PORT_SRCS} ${GEN_DIR}/sketch.cpp
    # port/ đứng trước game/ để pin_config.h, Arduino_GFX_Library.h... của board thắng
    INCLUDE_DIRS port game ${GEN_DIR}
    REQUIRES arduino-esp32 esp_lcd esp_driver_spi esp_driver_gpio esp_driver_i2s nvs_flash esp_wifi esp_partition esp_rom)

idf_build_get_property(python PYTHON)
add_custom_command(
    OUTPUT ${GEN_DIR}/sketch.cpp ${GEN_DIR}/proto.h
    COMMAND ${python} ${PROJECT_DIR}/tools/mksketch.py ${CMAKE_CURRENT_SOURCE_DIR}/game/TamaPoke.ino ${GEN_DIR}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/game/TamaPoke.ino ${PROJECT_DIR}/tools/mksketch.py
    VERBATIM)
add_custom_target(tamapoke_sketch DEPENDS ${GEN_DIR}/sketch.cpp ${GEN_DIR}/proto.h)
add_dependencies(${COMPONENT_LIB} tamapoke_sketch)

# Code game gốc được build bằng Arduino IDE với cảnh báo tắt; giữ nguyên như vậy.
target_compile_options(${COMPONENT_LIB} PRIVATE -w -Wno-error)

# ---- Sprite Pokémon -> phân vùng "sprites" (chọn trong menuconfig) ----
idf_build_get_property(XZ_SDKCONFIG SDKCONFIG)
set(XZ_REGIONS "")
foreach(r KANTO JOHTO HOENN SINNOH UNOVA KALOS ALOLA)
    if(CONFIG_XZ_SPR_${r})
        string(TOLOWER ${r} rl)
        list(APPEND XZ_REGIONS ${rl})
    endif()
endforeach()
string(REPLACE ";" "," XZ_REGIONS "${XZ_REGIONS}")
set(XZ_PAK_DIR "${CONFIG_XZ_SPR_PAK_DIR}")
if(NOT IS_ABSOLUTE "${XZ_PAK_DIR}")
    set(XZ_PAK_DIR "${PROJECT_DIR}/${XZ_PAK_DIR}")
endif()
file(GLOB XZ_PAKS "${XZ_PAK_DIR}/sprites-*.pak")
set(XZ_SPR_BIN ${CMAKE_BINARY_DIR}/sprites.bin)
# [xiaozhi] effect clips (sfx/) and per-species cries (cries/) go into the same image
set(XZ_SND_ARGS "")
set(XZ_SND_FILES "")
foreach(K SFX CRY)
    if(K STREQUAL "SFX")
        set(ON ${CONFIG_XZ_SFX})
        set(DIR "${CONFIG_XZ_SFX_DIR}")
        set(OPT --sfx)
    else()
        set(ON ${CONFIG_XZ_CRIES})
        set(DIR "${CONFIG_XZ_CRY_DIR}")
        set(OPT --cries)
    endif()
    if(ON)
        if(NOT IS_ABSOLUTE "${DIR}")
            set(DIR "${PROJECT_DIR}/${DIR}")
        endif()
        list(APPEND XZ_SND_ARGS ${OPT} ${DIR})
        file(GLOB F "${DIR}/*.wav")
        list(APPEND XZ_SND_FILES ${F})
    endif()
endforeach()
if(CONFIG_XZ_CRIES)
    list(APPEND XZ_SND_ARGS --cry-rate ${CONFIG_XZ_CRY_RATE})
endif()
if(CONFIG_XZ_SPR_EVO)
    set(XZ_EVO 1)
else()
    set(XZ_EVO 0)
endif()
if(CONFIG_XZ_SPR_GYMS)
    set(XZ_GYMS 1)
else()
    set(XZ_GYMS 0)
endif()
if(CONFIG_XZ_SPR_SHINY)
    set(XZ_SHINY 1)
else()
    set(XZ_SHINY 0)
endif()
add_custom_command(
    OUTPUT ${XZ_SPR_BIN}
    COMMAND ${python} ${PROJECT_DIR}/tools/mksprites.py
            --pak-dir ${XZ_PAK_DIR} --game ${CMAKE_CURRENT_SOURCE_DIR}/game
            --out ${XZ_SPR_BIN} --size 0xBE0000
            --regions "${XZ_REGIONS}" --list "${CONFIG_XZ_SPR_LIST}"
            --evo ${XZ_EVO} --gyms ${XZ_GYMS} --shiny ${XZ_SHINY} ${XZ_SND_ARGS}
    DEPENDS ${PROJECT_DIR}/tools/mksprites.py ${PROJECT_DIR}/tools/mkvoices.py ${XZ_SDKCONFIG} ${XZ_PAKS} ${XZ_SND_FILES}
            ${CMAKE_CURRENT_SOURCE_DIR}/game/dex.h ${CMAKE_CURRENT_SOURCE_DIR}/game/trainers.h
    VERBATIM)
add_custom_target(xz_sprites ALL DEPENDS ${XZ_SPR_BIN})
# idf.py flash ghi luôn ảnh sprite vào phân vùng, và nó có trong flash_args
esptool_py_flash_to_partition(flash "sprites" "${XZ_SPR_BIN}")
add_dependencies(flash xz_sprites)
