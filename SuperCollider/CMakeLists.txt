# SuperCollider's sound server (scsynth), built into Twinlane as a library.
# The SuperCollider sources are fetched, not copied here. They are GPL-3.0-or-later.
include (FetchContent)
set (SC_DIR "" CACHE PATH "Unpacked SuperCollider 3.14.1 source (empty: download it)")
if (NOT SC_DIR)
    FetchContent_Declare (supercollider
        URL https://github.com/supercollider/supercollider/releases/download/Version-3.14.1/SuperCollider-3.14.1-Source.tar.bz2
        URL_HASH SHA256=ee640c68777ae697682066ce5c4a8b7e56c5b223e76c79c13b5be5387ee55bb2
        SOURCE_SUBDIR do-not-build)
    FetchContent_MakeAvailable (supercollider)
    set (SC_DIR ${supercollider_SOURCE_DIR})
endif()

# libsndfile lets code read samples: WAV, AIFF and the other formats it knows by itself.
set (CMAKE_POLICY_VERSION_MINIMUM 3.15)          # it asks for an old CMake; this also makes it follow our choice of runtime
set (CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set (ENABLE_EXTERNAL_LIBS OFF CACHE BOOL "" FORCE)
set (ENABLE_MPEG OFF CACHE BOOL "" FORCE)
set (BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
set (BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set (BUILD_TESTING OFF CACHE BOOL "" FORCE)
set (ENABLE_CPACK OFF CACHE BOOL "" FORCE)
set (ENABLE_PACKAGE_CONFIG OFF CACHE BOOL "" FORCE)
set (INSTALL_PKGCONFIG_MODULE OFF CACHE BOOL "" FORCE)
FetchContent_Declare (sndfile URL https://github.com/libsndfile/libsndfile/releases/download/1.2.2/libsndfile-1.2.2.tar.xz
    URL_HASH SHA256=3799ca9924d3125038880367bf1468e53a1b7e3686a934f098b7e1d286cdb80e EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable (sndfile)

set (SC_VERSION_MAJOR 3) 
set (SC_VERSION_MINOR 14)
set (SC_VERSION_PATCH 1)
set (GIT_REF_TYPE release)
set (GIT_BRANCH_OR_TAG Version-3.14.1)
configure_file (${SC_DIR}/common/SC_Version.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/gen/SC_Version.hpp)

set (S ${SC_DIR}/server/scsynth)
set (C ${SC_DIR}/common)
set (P ${SC_DIR}/server/plugins)
set (sources ScServer.cpp ScServer.h
    ${S}/SC_BufGen.cpp ${S}/SC_CoreAudio.cpp ${S}/SC_Graph.cpp ${S}/SC_GraphDef.cpp ${S}/SC_Group.cpp
    ${S}/SC_Lib_Cintf.cpp ${S}/SC_Lib.cpp ${S}/SC_MiscCmds.cpp ${S}/SC_Node.cpp ${S}/SC_Rate.cpp ${S}/SC_SequencedCommand.cpp
    ${S}/SC_Str4.cpp ${S}/SC_Unit.cpp ${S}/SC_UnitDef.cpp ${S}/SC_World.cpp
    ${C}/SC_fftlib.cpp ${C}/fftlib.c ${C}/SC_AllocPool.cpp ${C}/SC_Errors.cpp ${C}/SC_Reply.cpp
    ${C}/SC_StringBuffer.cpp ${C}/SC_StringParser.cpp ${C}/Samp.cpp)
if (WIN32)
    list (APPEND sources ${C}/SC_Filesystem_win.cpp ${C}/SC_Win32Utils.cpp)
elseif (APPLE)
    message (FATAL_ERROR "The terminals are only set up for Windows and Linux so far")
else()
    list (APPEND sources ${C}/SC_Filesystem_unix.cpp)
endif()
foreach (u BinaryOp Chaos Delay Demand DynNoise Filter Gendyn Grain IO LF MulAdd Noise Osc Pan PhysicalModeling Reverb Test Trigger UnaryOp UnpackFFT)
    list (APPEND sources ${P}/${u}UGens.cpp)
endforeach()
foreach (u FFTInterfaceTable FFT_UGens PV_UGens PartitionedConvolution DiskIO_UGens
           Convolution FFT2InterfaceTable FeatureDetection PV_ThirdParty
           ML Loudness BeatTrack Onsets KeyTrack MFCC BeatTrack2 ML_SpecStats)
    list (APPEND sources ${P}/${u}.cpp)
endforeach()
list (APPEND sources ${P}/onsetsds.c)
if (WIN32)
    list (APPEND sources ${P}/UIUGens.cpp)   # MouseX, MouseY, KeyState
endif()

# Each of these plug-ins has a global called ft; built into one program they need different names.
set_source_files_properties (${P}/UnpackFFTUGens.cpp PROPERTIES COMPILE_DEFINITIONS ft=ft_unpack)
foreach (u Convolution FFT2InterfaceTable FeatureDetection PV_ThirdParty)
    set_source_files_properties (${P}/${u}.cpp PROPERTIES COMPILE_DEFINITIONS ft=ft_third)
endforeach()
foreach (u ML Loudness BeatTrack Onsets KeyTrack MFCC BeatTrack2 ML_SpecStats)
    set_source_files_properties (${P}/${u}.cpp PROPERTIES COMPILE_DEFINITIONS ft=ft_ml)
endforeach()

add_library (scserver STATIC ${sources} ${SC_DIR}/external_libraries/TLSF-2.4.6/src/tlsf.c)
target_include_directories (scserver PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/gen ${SC_DIR}/include/common ${C} ${SC_DIR}/include/server ${SC_DIR}/include/plugin_interface ${S} ${P}
    ${SC_DIR}/external_libraries/boost ${SC_DIR}/external_libraries ${SC_DIR}/external_libraries/nova-simd ${SC_DIR}/external_libraries/nova-tt ${SC_DIR}/external_libraries/boost_sync/include ${SC_DIR}/external_libraries/TLSF-2.4.6/src)
target_compile_definitions (scserver PRIVATE STATIC_PLUGINS SC_AUDIO_API=0 SC_FFT_GREEN SC_MEMORY_ALIGNMENT=32
    BOOST_DATE_TIME_NO_LIB BOOST_ALL_NO_LIB BOOST_CHRONO_HEADER_ONLY BOOST_CONFIG_SUPPRESS_OUTDATED_MESSAGE)
target_link_libraries (scserver PRIVATE SndFile::sndfile)
set_target_properties (scserver PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_STANDARD 17)
if (MSVC)
    target_compile_definitions (scserver PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0601 UNICODE _UNICODE _USE_MATH_DEFINES
        BOOST_INTERPROCESS_BOOTSTAMP_IS_SESSION_MANAGER_BASED _CRT_SECURE_NO_WARNINGS _SCL_SECURE_NO_WARNINGS _ENABLE_ATOMIC_ALIGNMENT_FIX)
    target_compile_options (scserver PRIVATE /bigobj /Zc:__cplusplus /w)
    target_link_libraries (scserver PRIVATE wsock32 ws2_32 winmm)
else()
    target_compile_options (scserver PRIVATE -w -fvisibility=hidden)
    target_link_libraries (scserver PRIVATE pthread dl rt)
endif()
include (SC3Plugins.cmake)

include (Language.cmake)
