# sc3-plugins: the community's sound generators for SuperCollider, built into the same library.
# The sources are fetched, not copied here. They are GPL-2.0-or-later (the Synthesis ToolKit inside is MIT style).
# Left out: LadspaUGen (loads other programs' plug-ins), PitchDetection and NCAnalysisUGens (need FFTW),
# HOAUGens, NovaDiskIO, AYUGens, BetablockerUGens and StkInst.
set (SC3_DIR "" CACHE PATH "Unpacked sc3-plugins 3.14.1 source (empty: download it)")
if (NOT SC3_DIR)
    FetchContent_Declare (sc3plugins
        URL https://github.com/supercollider/sc3-plugins/releases/download/Version-3.14.1/sc3-plugins-3.14.1-Source.tar.bz2
        URL_HASH SHA256=4e16a3d178cc2e728c613880dc72b62e4f314dc20e3a19d1da8494798d122af2
        SOURCE_SUBDIR do-not-build)
    FetchContent_MakeAvailable (sc3plugins)
    set (SC3_DIR ${sc3plugins_SOURCE_DIR})
endif()
set (X ${SC3_DIR}/source)
set (sc3 SC3Plugins.cpp)
foreach (d AntiAliasingOscillators ATK AuditoryModeling BatUGens BBCut2UGens BerlachUGens BhobUGens BlackrainUGens ChaosUGens
           ConcatUGens DEINDUGens DistortionUGens DWGUGens GlitchUGens JoshUGens LoopBufUGens MCLDUGens MdaUGens MembraneUGens
           Neuromodules NHUGens OteyPianoUGens QuantityUGens RFWUGens RMEQSuiteUGens SCMIRUGens SkUGens SLUGens StkUGens
           SummerUGens TagSystemUGens TJUGens VBAPUGens VOSIMUGens)
    file (GLOB found ${X}/${d}/*.cpp ${X}/${d}/*.c)
    list (APPEND sc3 ${found})
endforeach()
file (GLOB stk ${SC3_DIR}/external_libraries/stk/src/*.cpp)
list (FILTER stk EXCLUDE REGEX "/(Rt[^/]*|Inet[^/]*|Socket|Tcp[^/]*|UdpSocket|Thread|Mutex)\\.cpp$")

# They were written as separate plug-ins, so many use the same names. Each file gets names of its own.
foreach (f ${sc3} ${stk})
    get_filename_component (n ${f} NAME_WE)
    string (MAKE_C_IDENTIFIER ${n} n)
    if (f MATCHES "/OteyPianoUGens/")
        set (n Otey)        # one plug-in in several files
    endif()
    set_property (SOURCE ${f} APPEND PROPERTY COMPILE_DEFINITIONS ft=ft_x_${n})
endforeach()
function (rename_in file tag)
    foreach (n ${ARGN})
        set_property (SOURCE ${X}/${file} APPEND PROPERTY COMPILE_DEFINITIONS ${n}=${tag}_${n})
    endforeach()
endfunction()
rename_in (ChaosUGens/NoiseRing.cpp NoiseRing Chaos_Load)
rename_in (ChaosUGens/PredPrey.cpp PredPrey Chaos_Load)
rename_in (GlitchUGens/GlitchUGens.cpp Glitch Filter_Load)
rename_in (Neuromodules/Neuromodules.cpp Neuro TagSystem_Load)
rename_in (JoshUGens/JoshAmbiUGens.cpp JoshAmbi A2B_Ctor)
rename_in (BhobUGens/BhobChaos.cpp BhobChaos Mirroring)
foreach (f BBCut2UGens/BBCut2UGens BBCut2UGens/DrumTrack SCMIRUGens/BeatStatistics)
    get_filename_component (n ${f} NAME)
    rename_in (${f}.cpp ${n} contours phons eqlbandbins eqlbandsizes SCWorld_Allocator)
endforeach()
foreach (n JPverb Greyhole)
    rename_in (DEINDUGens/${n}Raw.cpp ${n} load api_version Faust Faust_Ctor Faust_Dtor Faust_next Faust_next_clear Faust_next_copy primes initState)
    string (TOUPPER ${n} up)
    set_property (SOURCE ${X}/DEINDUGens/${n}Raw.cpp APPEND PROPERTY COMPILE_DEFINITIONS "SC_FAUST_PREFIX=\"\"" mydsp=${up} NDEBUG)
endforeach()
foreach (n DWGBowed DWGPlucked)
    rename_in (DWGUGens/${n}.cpp ${n} PhaseDelay groupdelay evalrampedA evalrampedB complex_divide kill_denormals PhaseDelayDerive complex_multiply
        ValimakiDispersion volcar Nchoose PhaseIIR evalpoly evalpolyA evalpolyB CircularBuffer CircularBufferBase)
endforeach()

add_library (sc3plugins STATIC ${sc3} ${stk})
target_include_directories (sc3plugins PRIVATE $<TARGET_PROPERTY:scserver,INCLUDE_DIRECTORIES>
    ${X}/DEINDUGens/include ${SC3_DIR}/external_libraries/stk ${SC3_DIR}/external_libraries/stk/include ${SC3_DIR}/external_libraries/stk/src/include)
target_compile_definitions (sc3plugins PRIVATE $<TARGET_PROPERTY:scserver,COMPILE_DEFINITIONS>)
if (WIN32)
    target_compile_definitions (sc3plugins PRIVATE __OS_WINDOWS__ __LITTLE_ENDIAN__)   # for the Synthesis ToolKit
else()
    target_compile_definitions (sc3plugins PRIVATE __LITTLE_ENDIAN__)
endif()
set_target_properties (sc3plugins PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_STANDARD 17)
target_compile_options (sc3plugins PRIVATE $<TARGET_PROPERTY:scserver,COMPILE_OPTIONS>)
target_link_libraries (scserver PRIVATE sc3plugins)
