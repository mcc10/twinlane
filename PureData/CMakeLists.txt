# Pure Data's engine, through libpd, with many patches at once. Only its sources are taken; it is built here as one static library.
include (FetchContent)
FetchContent_Declare (puredata URL https://github.com/pure-data/pure-data/archive/f009fd8d7b537e209e09898d487fdf1bf547da2b.tar.gz
    URL_HASH SHA256=29ad07f1f13dd199e2ebcd3c486dca4c496e4874dd856c925dc3891e11e58267 SOURCE_SUBDIR do-not-build)
FetchContent_Declare (libpd URL https://github.com/libpd/libpd/archive/ba0dc63262901d658af8bbda5e619a60fa975e78.tar.gz
    URL_HASH SHA256=7432b9108d6741f8ca5fd786ce83ed391d92b5197e93fd3762a5e81ae663095d SOURCE_SUBDIR do-not-build)
FetchContent_MakeAvailable (puredata libpd)

set (S ${puredata_SOURCE_DIR}/src) 
set (X ${puredata_SOURCE_DIR}/extra)
set (W ${libpd_SOURCE_DIR}/libpd_wrapper)
set (names d_arithmetic d_array d_ctl d_dac d_delay d_fft d_fft_fftsg d_filter d_global d_math d_misc d_osc d_resample d_soundfile d_soundfile_aiff d_soundfile_caf d_soundfile_next d_soundfile_wave d_ugen
    g_all_guis g_array g_bang g_canvas g_clone g_editor g_editor_extras g_graph g_guiconnect g_io g_mycanvas g_numbox g_radio g_readwrite g_rtext g_scalar g_slider g_template g_text g_toggle g_traversal g_undo g_vumeter
    m_atom m_binbuf m_class m_conf m_glob m_memory m_obj m_pd m_sched s_audio s_audio_dummy s_inter s_inter_gui s_loader s_main s_net s_path s_print s_utf8
    x_acoustics x_arithmetic x_array x_connective x_file x_gui x_interface x_list x_midi x_misc x_net x_scalar x_text x_time x_vexp x_vexp_fun x_vexp_if)
set (files)
foreach (n ${names})
  list (APPEND files ${S}/${n}.c)
endforeach()
foreach (n bob~ bonk~ choice fiddle~ loop~ lrshift~ pique sigmund~ stdout)
  list (APPEND files ${X}/${n}/${n}.c)
endforeach()
list (APPEND files ${X}/pd~/pdsched.c ${X}/pd~/pd~.c ${W}/s_libpdmidi.c ${W}/x_libpdreceive.c ${W}/z_hooks.c ${W}/z_libpd.c)
# Pd keeps a list of the libraries it has loaded, by the address of their names. Names belong to one copy of Pd and go when it goes, so an old
# address could later be another object's name, which was then taken for loaded. Nothing is loaded from outside here, so the list is not asked.
file (READ ${S}/s_loader.c loader)
string (REPLACE "        if (ll->ll_name == s)\n            return (1);\n" "        (void) s;\n" mended "${loader}")
if (mended STREQUAL loader)
  message (FATAL_ERROR "s_loader.c is not as expected")
endif()
file (GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/s_loader_mended.c CONTENT "$<1:>${mended}")
list (REMOVE_ITEM files ${S}/s_loader.c)
list (APPEND files ${CMAKE_CURRENT_BINARY_DIR}/s_loader_mended.c)
add_library (twinlane_pd STATIC ${files})
target_include_directories (twinlane_pd PUBLIC ${W} ${S})
target_compile_definitions (twinlane_pd PUBLIC PD=1 PDINSTANCE=1 PDTHREADS=1 PRIVATE PD_INTERNAL=1 USEAPI_DUMMY=1 LIBPD_EXTRA=1 LIBPD_NO_NUMERIC=1)
set_target_properties (twinlane_pd PROPERTIES POSITION_INDEPENDENT_CODE ON UNITY_BUILD OFF)
if (MSVC)
  target_include_directories (twinlane_pd PRIVATE win)
  target_compile_definitions (twinlane_pd PRIVATE WIN32_LEAN_AND_MEAN HAVE_STRUCT_TIMESPEC _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE PUBLIC "PD_LONGINTTYPE=long long")
  target_compile_options (twinlane_pd PRIVATE /w /experimental:c11atomics /std:c11)
  target_link_libraries (twinlane_pd PUBLIC ws2_32)
else()
  target_compile_definitions (twinlane_pd PRIVATE HAVE_ALLOCA_H=1 HAVE_ENDIAN_H=1 HAVE_UNISTD_H=1)
  target_compile_options (twinlane_pd PRIVATE -w -O3 -ffast-math)
  target_link_libraries (twinlane_pd PUBLIC m pthread ${CMAKE_DL_LIBS})
endif()
