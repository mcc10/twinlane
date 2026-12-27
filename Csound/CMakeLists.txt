# Csound's engine as one static library. Its lexers and parsers are made by flex and bison; generated/ holds them ready made, so neither is needed.
include (FetchContent)
FetchContent_Declare (csound URL https://github.com/csound/csound/archive/774d2a8c206abb7064d72671c9667269433cd5a9.tar.gz
    URL_HASH SHA256=e471f954293aaebc1829e77f2bcb034b2f76475ebaa32527a216b4ed32945c63 SOURCE_SUBDIR do-not-build)
FetchContent_MakeAvailable (csound)
set (sources
    Engine/auxfd.c Engine/cfgvar.c Engine/corfiles.c Engine/cs_new_dispatch.c Engine/cs_par_base.c Engine/csound_data_structures.c
    Engine/csound_orc_compile.c Engine/csound_orc_expressions.c Engine/csound_orc_optimize.c Engine/csound_orc_semantics.c Engine/csound_orc_structs.c
    Engine/csound_pre_shared.c Engine/csound_standard_types.c Engine/csound_type_system.c Engine/entry.c Engine/environ.c Engine/extract.c
    Engine/fgens.c Engine/filesys.c Engine/insert.c Engine/linevent.c Engine/memalloc.c Engine/memfiles.c Engine/musmon.c Engine/namedins.c
    Engine/new_orc_parser.c Engine/opcode_deprecation.c Engine/rdscor.c Engine/scsort.c Engine/scxtract.c Engine/sort.c Engine/srconvert.c
    Engine/sread.c Engine/swritestr.c Engine/symbtab.c Engine/twarp.c Engine/udo.c Engine/ugen.c InOut/circularbuffer.c InOut/libmpadec/layer1.c
    InOut/libmpadec/layer2.c InOut/libmpadec/layer3.c InOut/libmpadec/mp3dec.c InOut/libmpadec/mpadec.c InOut/libmpadec/synth.c
    InOut/libmpadec/tables.c InOut/libsnd.c InOut/libsnd_u.c InOut/midifile.c InOut/midirecv.c InOut/midisend.c InOut/soundfile.c InOut/winEPS.c
    InOut/winascii.c InOut/windin.c InOut/window.c OOps/aops.c OOps/array_ops.c OOps/assert_ops.c OOps/audio_mul_add.c OOps/bus.c OOps/cmath.c
    OOps/compile_ops.c OOps/complex_ops.c OOps/diskin2.c OOps/disprep.c OOps/dumpf.c OOps/fftlib.c OOps/goto_ops.c OOps/inst_ops.c OOps/json_ops.c
    OOps/lpred.c OOps/midiinterop.c OOps/midiops.c OOps/midiops2.c OOps/midiops3.c OOps/midiout.c OOps/mxfft.c OOps/oscils.c OOps/pffft.c
    OOps/pffft_double.c OOps/pitch0.c OOps/pstream.c OOps/pvfileio.c OOps/pvsanal.c OOps/random.c OOps/readline.c OOps/remote.c OOps/schedule.c
    OOps/sndinfUG.c OOps/str_ops.c OOps/structs.c OOps/ugens1.c OOps/ugens2.c OOps/ugens3.c OOps/ugens4.c OOps/ugens5.c OOps/ugens6.c OOps/ugrw1.c
    OOps/ugtabs.c OOps/vdelay.c OOps/wavelet_coeffs.c OOps/wavelets.c Opcodes/Vosim.c Opcodes/afilters.c Opcodes/ambicode.c Opcodes/ambicode1.c
    Opcodes/ampmidid.cpp Opcodes/arrayops.cpp Opcodes/arrays.c Opcodes/babo.c Opcodes/bbcut.c Opcodes/bformdec2.cpp Opcodes/bilbar.c Opcodes/biquad.c
    Opcodes/bowedbar.c Opcodes/buchla.c Opcodes/butter.c Opcodes/cellular.c Opcodes/clfilt.c Opcodes/compress.c Opcodes/control.c Opcodes/counter.c
    Opcodes/cpumeter.c Opcodes/cross2.c Opcodes/crossfm.c Opcodes/dam.c Opcodes/date.c Opcodes/dbap.c Opcodes/dcblockr.c Opcodes/doppler.cpp
    Opcodes/dsputil.c Opcodes/emugens/emugens.c Opcodes/emugens/scugens.c Opcodes/eqfil.c Opcodes/exciter.c Opcodes/fareygen.c Opcodes/fareyseq.c
    Opcodes/filter.c Opcodes/flanger.c Opcodes/fm4op.c Opcodes/follow.c Opcodes/fout.c Opcodes/framebuffer.c Opcodes/freeverb.c Opcodes/ftconv.c
    Opcodes/ftest.c Opcodes/ftgen.c Opcodes/ftsamplebank.cpp Opcodes/gab/gab.c Opcodes/gab/hvs.c Opcodes/gab/newgabopc.c Opcodes/gab/tabmorph.c
    Opcodes/gab/vectorial.c Opcodes/gammatone.c Opcodes/gendy.c Opcodes/grain.c Opcodes/grain4.c Opcodes/harmon.c Opcodes/hrtfearly.c Opcodes/hrtferX.c
    Opcodes/hrtfopcodes.c Opcodes/hrtfreverb.c Opcodes/ifd.c Opcodes/lfsr.cpp Opcodes/liveconv.c Opcodes/locsig.c Opcodes/loscilx.c Opcodes/lowpassr.c
    Opcodes/lufs.c Opcodes/mandolin.c Opcodes/metro.c Opcodes/minmax.c Opcodes/mixer.cpp Opcodes/modal4.c Opcodes/modmatrix.c Opcodes/moog1.c
    Opcodes/mp3in.c Opcodes/newfils.c Opcodes/nlfilt.c Opcodes/oscbnk.c Opcodes/padsynth_gen.cpp Opcodes/pan2.c Opcodes/partials.c Opcodes/partikkel.c
    Opcodes/paulstretch.c Opcodes/phisem.c Opcodes/physmod.c Opcodes/physutil.c Opcodes/pinker.c Opcodes/pitch.c Opcodes/pitchtrack.c
    Opcodes/platerev.c Opcodes/pluck.c Opcodes/psynth.c Opcodes/pvadd.c Opcodes/pvinterp.c Opcodes/pvlock.c Opcodes/pvoc.c Opcodes/pvocext.c
    Opcodes/pvread.c Opcodes/pvs_ops.c Opcodes/pvsband.c Opcodes/pvsbasic.c Opcodes/pvsbuffer.c Opcodes/pvscent.c Opcodes/pvsdemix.c Opcodes/pvsgendy.c
    Opcodes/pvsops.cpp Opcodes/quadbezier.c Opcodes/remap.c Opcodes/repluck.c Opcodes/reverbsc.c Opcodes/savgol.c Opcodes/sc_noise.c Opcodes/scansyn.c
    Opcodes/scansynx.c Opcodes/scoreline.c Opcodes/select.c Opcodes/seqtime.c Opcodes/sequencer.c Opcodes/serial.c Opcodes/sfont.c Opcodes/shaker.c
    Opcodes/shape.c Opcodes/signalflowgraph.cpp Opcodes/singwave.c Opcodes/sndloop.c Opcodes/sndwarp.c Opcodes/sockrecv.c Opcodes/socksend.c
    Opcodes/space.c Opcodes/spat3d.c Opcodes/spectra.c Opcodes/squinewave.c Opcodes/stdopcod.c Opcodes/sterrain.c Opcodes/stm.c Opcodes/strlosc.c
    Opcodes/syncgrain.c Opcodes/system_call.c Opcodes/tabaudio.c Opcodes/tabsum.c Opcodes/tl/fractalnoise.cpp Opcodes/trigEnvSegs.cpp
    Opcodes/ugakbari.c Opcodes/ugens7.c Opcodes/ugens8.c Opcodes/ugens9.c Opcodes/ugensa.c Opcodes/uggab.c Opcodes/ugmoss.c Opcodes/ugnorman.c
    Opcodes/ugsc.c Opcodes/urandom.c Opcodes/vaops.c Opcodes/vbap.c Opcodes/vpvoc.c Opcodes/wave-terrain.c Opcodes/wpfilters.c Opcodes/wterrain2.c
    Opcodes/zak.c Top/argdecode.c Top/csPerfThread.cpp Top/csmodule.c Top/csound.c Top/csound_debug.c Top/csound_events.c Top/csound_messages.c
    Top/csound_perf.c Top/csound_rtio.c Top/csound_time.c Top/getstring.c Top/main.c Top/new_opts.c Top/one_file.c Top/opcode.c Top/server.c
    Top/threads.c Top/threadsafe.c Top/utility.c third_party/yyjson/yyjson.c)
list (TRANSFORM sources PREPEND ${csound_SOURCE_DIR}/)
# Faults of this version of Csound that would close Twinlane. mend (file  what stands there  what should  ...)
function (mend file)
  file (READ ${csound_SOURCE_DIR}/${file} text)
  set (rest ${ARGN})
  while (rest)
    list (POP_FRONT rest from to)
    string (REPLACE "@" ";" from "${from}")
    string (REPLACE "@" ";" to "${to}")
    string (FIND "${text}" "${from}" at)
    if (at EQUAL -1)
      message (FATAL_ERROR "${file} of Csound is not as expected: ${from}")
    endif()
    string (REPLACE "${from}" "${to}" text "${text}")
  endwhile()
  get_filename_component (name ${file} NAME_WE)
  file (GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${name}_mended.c CONTENT "$<1:>${text}")
  list (REMOVE_ITEM sources ${csound_SOURCE_DIR}/${file})
  list (APPEND sources ${CMAKE_CURRENT_BINARY_DIR}/${name}_mended.c)
  set (sources ${sources} PARENT_SCOPE)
endfunction()
# After a mistake in the code, parts of what was read have been freed already, and it freed them again. A few kilobytes are left until the patch closes.
mend (Engine/new_orc_parser.c "        csoundDeleteTree(csound, cleanupTree)@\n        if (typeTable != NULL) {" "        if (typeTable != NULL) {")
# An instrument that starts itself at once would never let go: at most 500 notes begin in one moment, and the rest are left out.
# A patch comes along with a song and plays at once, so it must not be able to start programs on the computer.
mend (Opcodes/system_call.c "      return call_system(csound, p)@" "      return *p->res = FL(-1.0), OK@" "      return (call_system(csound, p))@" "      return *p->res = FL(-1.0), OK@")
mend (Engine/musmon.c "static int32_t process_rt_score_event(CSOUND *csound, EVTNODE *e)
{
  EVTBLK *evt = &e->evt@
  int32_t retval@
" "#ifdef _MSC_VER
#define TL_OWN __declspec(thread)
#else
#define TL_OWN __thread
#endif
static int32_t process_rt_score_event(CSOUND *csound, EVTNODE *e)
{
  EVTBLK *evt = &e->evt@
  int32_t retval@
  static TL_OWN CSOUND *who@
  static TL_OWN int64_t when@
  static TL_OWN int32_t many@
  if (who != csound || when != (int64_t) engine_time_samples(csound)) {
    who = csound@
    when = (int64_t) engine_time_samples(csound)@
    many = 0@
  }
  if (++many > 500) {
    if (evt->strarg != NULL) {
      csound->Free(csound, evt->strarg)@
      evt->strarg = NULL@
    }
    recycle_rt_event(csound, e)@
    return 0@
  }
")
# A loop with no end would hold up all sound for ever. After four million turns in one moment its note stops, with a message.
mend (OOps/goto_ops.c "int32_t igoto(CSOUND *csound, GOTO *p)
{" "#ifdef _MSC_VER
#define TL_OWN __declspec(thread)
#else
#define TL_OWN __thread
#endif
static int32_t tl_endless(CSOUND *csound, void *note)
{
  static TL_OWN CSOUND *who@
  static TL_OWN void *which@
  static TL_OWN uint64_t when@
  static TL_OWN int32_t many@
  if (who != csound || which != note || when != (uint64_t) csound->kcounter) {
    who = csound@
    which = note@
    when = (uint64_t) csound->kcounter@
    many = 0@
  }
  return ++many > 4000000@
}
int32_t igoto(CSOUND *csound, GOTO *p)
{
  if (tl_endless(csound, p->h.insdshead)) return csound->InitError(csound, \"a loop here never ends\")@"
  "int32_t kgoto(CSOUND *csound, GOTO *p)
{" "int32_t kgoto(CSOUND *csound, GOTO *p)
{
  if (tl_endless(csound, p->h.insdshead)) return csound->PerfError(csound, &(p->h), \"a loop here never ends\")@")
# xin and xout outside an opcode wrote to nowhere.
mend (Engine/udo.c
  "  OPCOD_IOBUFS *buf = (OPCOD_IOBUFS*) p->h.insdshead->opcod_iobufs@\n  buf->inargs =  p->args@" "  OPCOD_IOBUFS *buf = (OPCOD_IOBUFS*) p->h.insdshead->opcod_iobufs@\n  if (buf == NULL) return csound->InitError(csound, \"xin belongs inside an opcode\")@\n  buf->inargs =  p->args@"
  "  buf = (OPCOD_IOBUFS*) p->h.insdshead->opcod_iobufs@\n  parent_sr = buf->parent_ip->esr@" "  buf = (OPCOD_IOBUFS*) p->h.insdshead->opcod_iobufs@\n  if (buf == NULL) return csound->InitError(csound, \"xout belongs inside an opcode\")@\n  parent_sr = buf->parent_ip->esr@")
# A note whose instrument has been deleted has nothing left to count.
mend (Engine/insert.c "      PERF_ATOMIC_ADD(csound->engineState.instrtxtp[current->insno]->active, -1)@
      if (current->xtratim > 0)
        PERF_ATOMIC_ADD(csound->engineState.instrtxtp[current->insno]->pending_release, -1)@
      subtract_cpu_power(csound,
        csound->engineState.instrtxtp[current->insno]->cpuload)@" "      if (csound->engineState.instrtxtp[current->insno] != NULL) {
      PERF_ATOMIC_ADD(csound->engineState.instrtxtp[current->insno]->active, -1)@
      if (current->xtratim > 0)
        PERF_ATOMIC_ADD(csound->engineState.instrtxtp[current->insno]->pending_release, -1)@
      subtract_cpu_power(csound,
        csound->engineState.instrtxtp[current->insno]->cpuload)@
      }"
  # An instrument that starts itself would go on for ever: at most 500 at a time, unless maxalloc says otherwise.
  "tp->maxalloc > 0 && PERF_ATOMIC_GET(tp->active) >= tp->maxalloc" "PERF_ATOMIC_GET(tp->active) >= (tp->maxalloc > 0 ? tp->maxalloc : 500)"
  "    if (PERF_ATOMIC_GET(tp->active) >= tp->maxalloc) {" "    if (PERF_ATOMIC_GET(tp->active) >= (tp->maxalloc > 0 ? tp->maxalloc : 500)) {")
add_library (twinlane_csound STATIC ${sources} generated/csound_orclex.c generated/csound_orcparse.c generated/csound_prelex.c generated/csound_prslex.c)
target_include_directories (twinlane_csound PUBLIC generated ${csound_SOURCE_DIR}/include PRIVATE ${csound_SOURCE_DIR} ${csound_SOURCE_DIR}/H ${csound_SOURCE_DIR}/Engine ${csound_SOURCE_DIR}/util)
set_source_files_properties (${csound_SOURCE_DIR}/OOps/pffft.c ${csound_SOURCE_DIR}/OOps/pffft_double.c PROPERTIES INCLUDE_DIRECTORIES ${csound_SOURCE_DIR}/third_party/pffft/include/pffft)
target_compile_definitions (twinlane_csound PUBLIC USE_DOUBLE CSOUND_STATIC PRIVATE __BUILDING_LIBCSOUND CS_INTERNAL PARCS NDEBUG USE_LIBSNDFILE USE_LRINT HAVE_FCNTL_H HAVE_INTTYPES_H HAVE_STDINT_H HAVE_SYS_TYPES_H HAVE_DIRENT_H
    # SuperCollider's engine, in the same program, has functions of these names
    eq_aa=csound_eq_aa eq_ak=csound_eq_ak eq_ka=csound_eq_ka ge_aa=csound_ge_aa ge_ak=csound_ge_ak ge_ka=csound_ge_ka gt_aa=csound_gt_aa gt_ak=csound_gt_ak gt_ka=csound_gt_ka le_aa=csound_le_aa le_ak=csound_le_ak le_ka=csound_le_ka lt_aa=csound_lt_aa lt_ak=csound_lt_ak lt_ka=csound_lt_ka
    HAVE_SOCKETS NO_FLTK_THREADS CS_DEFAULT_PLUGINDIR="none" CS_DEFAULT_USER_PLUGINDIR="none" "yyjson_api=" YYJSON_DISABLE_UTILS=1 YYJSON_DISABLE_INCR_READER=1)
target_link_libraries (twinlane_csound PUBLIC SndFile::sndfile)
set_target_properties (twinlane_csound PROPERTIES POSITION_INDEPENDENT_CODE ON C_STANDARD 11 C_EXTENSIONS ON UNITY_BUILD OFF)
if (MSVC)
  target_include_directories (twinlane_csound PRIVATE win)
  target_compile_options (twinlane_csound PRIVATE /FI${CMAKE_CURRENT_SOURCE_DIR}/win/compat.h)
  target_compile_definitions (twinlane_csound PRIVATE WIN32 HAVE_IO_H YY_NO_UNISTD_H _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE _USE_MATH_DEFINES)
  target_compile_options (twinlane_csound PRIVATE /w /bigobj)
  target_link_libraries (twinlane_csound PUBLIC ws2_32)
  set_source_files_properties (${csound_SOURCE_DIR}/OOps/audio_mul_add.c PROPERTIES COMPILE_OPTIONS "/fp:strict" COMPILE_DEFINITIONS CSOUND_FUSION_STRICT_FP=1)
else()
  target_compile_definitions (twinlane_csound PRIVATE LINUX PIPES _GNU_SOURCE HAVE_UNISTD_H HAVE_SYS_TIME_H HAVE_SYS_SOCKET_H HAVE_TERMIOS_H HAVE_EXECINFO_H HAVE_VALUES_H HAVE_STRTOD_L HAVE_STRTOK_R HAVE_STRLCAT HAVE_ATOMIC_BUILTIN HAVE_PTHREAD HAVE_PTHREAD_SPIN_LOCK HAVE_PTHREAD_BARRIER_INIT)
  target_compile_options (twinlane_csound PRIVATE -w -O3 -ffast-math -fno-finite-math-only -fvisibility=hidden)
  target_link_libraries (twinlane_csound PUBLIC m pthread ${CMAKE_DL_LIBS})
  set_source_files_properties (${csound_SOURCE_DIR}/OOps/audio_mul_add.c PROPERTIES COMPILE_OPTIONS "-fno-fast-math;-ffp-contract=off" COMPILE_DEFINITIONS CSOUND_FUSION_STRICT_FP=1)
endif()
# ChucK's engine has functions of the same names, and both end up in one program.
target_compile_definitions (twinlane_csound PRIVATE ADSR_tick=cs_ADSR_tick BiQuad_tick=cs_BiQuad_tick Envelope_tick=cs_Envelope_tick FormSwep_tick=cs_FormSwep_tick OnePole_tick=cs_OnePole_tick OneZero_tick=cs_OneZero_tick TwoZero_tick=cs_TwoZero_tick)
