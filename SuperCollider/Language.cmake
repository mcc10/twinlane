# SuperCollider's language, sclang, as a small helper program that Twinlane carries inside itself (Source/Code.cpp unpacks it when it is
# first needed), so that code can be written without installing SuperCollider. It has no windows of its own: a SuperCollider that is
# installed is used for that. The sources are SuperCollider's own, fetched by CMakeLists.txt.
set (L ${SC_DIR}/lang)
set (X ${SC_DIR}/external_libraries)
file (GLOB lang_prim ${L}/LangPrimSource/Pyr*.cpp)
file (GLOB lang_src ${L}/LangSource/*.cpp)
list (FILTER lang_src EXCLUDE REGEX "cmdLineFuncs|SC_TerminalClient_|AppDelegate")
file (GLOB lang_boost ${X}/boost/libs/program_options/src/*.cpp ${X}/boost/libs/regex/src/*.cpp ${X}/boost/libs/thread/src/*.cpp ${X}/yaml-cpp/src/*.cpp)
if (WIN32)
    file (GLOB lang_more ${X}/boost/libs/thread/src/win32/*.cpp ${X}/portmidi/pm_common/*.c ${X}/portmidi/pm_win/*.c ${X}/portmidi/porttime/*.c)
    list (APPEND lang_more ${C}/SC_Win32Utils.cpp ${C}/SC_Filesystem_win.cpp ${SC_DIR}/platform/windows/compat_stuff/getopt/getopt.c ${L}/LangPrimSource/SC_PortMidi.cpp)
else()
    file (GLOB lang_more ${X}/boost/libs/thread/src/pthread/*.cpp)
    list (REMOVE_ITEM lang_more ${X}/boost/libs/thread/src/pthread/once_atomic.cpp)
    list (APPEND lang_more ${C}/SC_Filesystem_unix.cpp ${L}/LangPrimSource/SC_LID.cpp)
endif()
add_executable (twinlane_sclang ${lang_prim} ${lang_src} ${lang_boost} ${lang_more} ${L}/LangSource/cmdLineFuncs.cpp ${L}/LangSource/Bison/lang11d_tab.cpp
    ${L}/LangPrimSource/SC_LinkClock.cpp ${L}/LangPrimSource/SC_AudioDevicePrim.cpp ${L}/LangPrimSource/SC_ComPort.cpp ${L}/LangPrimSource/OSCData.cpp
    ${C}/fftlib.c ${C}/Samp.cpp ${C}/SC_AllocPool.cpp ${C}/SC_Reply.cpp ${C}/SC_StringBuffer.cpp ${C}/SC_StringParser.cpp ${C}/SC_TextUtils.cpp ${C}/sc_popen.cpp
    ${SC_DIR}/SCDoc/SCDoc.cpp ${SC_DIR}/SCDoc/SCDoc.tab.cpp ${SC_DIR}/SCDoc/lex.scdoc.cpp ${SC_DIR}/SCDoc/SCDocPrim.cpp ${X}/TLSF-2.4.6/src/tlsf.c)
target_include_directories (twinlane_sclang PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/gen ${SC_DIR}/include/common ${SC_DIR}/include/lang ${SC_DIR}/include/plugin_interface ${SC_DIR}/include/server ${C} ${L}/LangSource ${L}/LangPrimSource ${L}/LangSource/Bison
    ${X}/nova-tt ${X}/boost ${X}/boost_sync/include ${X}/yaml-cpp/include ${X}/TLSF-2.4.6/src ${SC_DIR}/SCDoc ${X} ${SC_DIR}/platform/windows/compat_stuff ${SC_DIR}/platform/windows/compat_stuff/getopt ${X}/portmidi/pm_common ${X}/portmidi/pm_win ${X}/portmidi/porttime)
target_compile_definitions (twinlane_sclang PRIVATE USE_SC_TERMINAL_CLIENT NO_INTERNAL_SERVER YYSTACK_USE_ALLOC BOOST_ALL_NO_LIB BOOST_THREAD_USE_LIB BOOST_THREAD_BUILD_LIB BOOST_CONFIG_SUPPRESS_OUTDATED_MESSAGE BOOST_DATE_TIME_NO_LIB BOOST_CHRONO_HEADER_ONLY YAML_CPP_STATIC_DEFINE SC_MEMORY_ALIGNMENT=32 SC_FFT_GREEN)
target_link_libraries (twinlane_sclang PRIVATE SndFile::sndfile)
set_target_properties (twinlane_sclang PROPERTIES CXX_STANDARD 17 OUTPUT_NAME sclang RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/language)
if (WIN32)
    target_compile_definitions (twinlane_sclang PRIVATE HAVE_PORTMIDI HAVE_ISXDIGIT WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0601 UNICODE _UNICODE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS _SCL_SECURE_NO_WARNINGS _ENABLE_ATOMIC_ALIGNMENT_FIX)
    target_compile_options (twinlane_sclang PRIVATE /bigobj /Zc:__cplusplus /w)
    target_link_libraries (twinlane_sclang PRIVATE wsock32 ws2_32 iphlpapi winmm shell32 ole32)
else()
    target_compile_options (twinlane_sclang PRIVATE -w)
    target_link_libraries (twinlane_sclang PRIVATE pthread dl rt)
endif()
# The program, its classes and its help, as one file for inside Twinlane.
set (LANGUAGE_ZIP ${CMAKE_CURRENT_BINARY_DIR}/sclang.zip)
add_custom_command (OUTPUT ${LANGUAGE_ZIP}
    COMMAND ${CMAKE_COMMAND} -DOUT=${LANGUAGE_ZIP} -DEXE=$<TARGET_FILE:twinlane_sclang> -DSC=${SC_DIR} -DVERSION=${SC_VERSION_MAJOR}.${SC_VERSION_MINOR}.${SC_VERSION_PATCH} -P ${CMAKE_CURRENT_SOURCE_DIR}/pack-language.cmake
    DEPENDS twinlane_sclang ${CMAKE_CURRENT_SOURCE_DIR}/pack-language.cmake VERBATIM)
add_custom_target (twinlane_language DEPENDS ${LANGUAGE_ZIP})
set (LANGUAGE_ZIP ${LANGUAGE_ZIP} PARENT_SCOPE)
target_compile_definitions (scserver PUBLIC TWINLANE_SC_VERSION="${SC_VERSION_MAJOR}.${SC_VERSION_MINOR}.${SC_VERSION_PATCH}")
