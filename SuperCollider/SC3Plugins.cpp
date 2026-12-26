// Tells the sound engine about every generator of sc3-plugins (see SC3Plugins.cmake).
#include "SC_PlugIn.h"
#include "Stk.h"
#define EACH(X) \
    X (AntiAliasingOscillators_Load) X (ATK_Load) X (AuditoryModeling_Load) X (BatPV_Load) X (Bat_Load) X (BBCut2UGens_Load)  \
    X (DrumTrack_Load) X (Berlach_Load) X (BhobChaos_Load) X (BhobPV_Load) X (BhobFilt_Load) X (BhobGrains_Load)  \
    X (BhobNoise_Load) X (Blackrain_Load) X (NoiseRing_Chaos_Load) X (PredPrey_Chaos_Load) X (Concat_Load) X (DiodeRingMod_Load)  \
    X (RMS_Load) X (ComplexRes_Load) X (Ladspa_Load) X (DWGBowed_Load) X (DWGPlucked_Load) X (Glitch_Filter_Load)  \
    X (Ambisonic_Load) X (JoshAmbi_Load) X (JoshGrain_Load) X (JoshPV_Load) X (Josh_Load) X (PermUGens_Load) X (LoopBuf_Load)  \
    X (MCLDBuffer_Load) X (MCLDCepstrum_Load) X (MCLDChaos_Load) X (MCLDDistortion_Load) X (MCLDFFT_Load) X (MCLDFilter_Load)  \
    X (MCLDGetEnv_Load) X (MCLDOsc_Load) X (MCLDPoll_Load) X (MCLDSOM_Load) X (MCLDSparseUGens_Load) X (MCLDTree_Load)  \
    X (MCLDTriggeredStats_Load) X (Mda_Load) X (Membrane_Load) X (Neuro_TagSystem_Load) X (NHUGens_Load)  \
    X (OteyPianoStrings_Load) X (QuantityUGens_Load) X (RFW_Load) X (RMEQSuite_Load) X (AttackSlope_Load)  \
    X (BeatStatistics_Load) X (Chromagram_Load) X (FeatureSave_Load) X (KeyClarity_Load) X (KeyMode_Load)  \
    X (OnsetStatistics_Load) X (SensoryDissonance_Load) X (FM7_Load) X (SLUGens_Load) X (Stk_Load) X (Summer_Load)  \
    X (TagSystem_Load) X (TJUgens_Load) X (VBAP_Load) X (VOSIM_Load) 
#define DECLARE(f) void f (InterfaceTable*);
EACH (DECLARE)
extern "C" { void JPverb_load (InterfaceTable*); void Greyhole_load (InterfaceTable*); }

void loadSC3Plugins (InterfaceTable* t)
{
   #define CALL(f) f (t);
    EACH (CALL)
    JPverb_load (t); Greyhole_load (t);
}
void setStkSamples (const char* folder) { stk::Stk::setRawwavePath (folder); }
