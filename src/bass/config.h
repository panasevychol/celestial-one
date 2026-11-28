// Plugin identity and format settings, read by iPlug2.
//
// WARNING: after the first public release, PLUG_UNIQUE_ID and PLUG_MFR_ID must never
// change, or users' DAW projects stop finding the plugin. The same IDs are repeated in
// resources/CelestialBass-AU-Info.plist (subtype / manufacturer): keep them in sync.

// Display names, shown in DAWs. Spaces are fine for VST3/AU (iPlug2's "no spaces" note only
// matters for its web targets). File/bundle names use BUNDLE_NAME below, without spaces.
#define PLUG_NAME "Celestial Bass"
// Manufacturer: the brand "Oppy's" (2026-11-28; it can change later without breaking users'
// projects, unlike the IDs). Also in the AU "name" ("<manufacturer>: <plugin>") in
// resources/CelestialBass-AU-Info.plist. The copyright stays with the author.
#define PLUG_MFR "Oppy's"
// Version: set by scripts/set-version.sh (CI sets it from the release tag).
#define PLUG_VERSION_HEX 0x00000100
#define PLUG_VERSION_STR "0.1.0"
#define PLUG_UNIQUE_ID 'Cel2'
#define PLUG_MFR_ID 'COne'
#define PLUG_URL_STR "https://github.com/panasevychol/celestial-one"
#define PLUG_EMAIL_STR ""
#define PLUG_COPYRIGHT_STR "Copyright 2026 Oleh Panasevych"
#define PLUG_CLASS_NAME CelestialBass

#define BUNDLE_NAME "CelestialBass"
#define BUNDLE_MFR "CelestialOne"
#define BUNDLE_DOMAIN "com"

#define SHARED_RESOURCES_SUBPATH "CelestialBass"

// Mono bass in; mono or stereo (dual-mono) out.
#define PLUG_CHANNEL_IO "1-1 1-2 2-2"

#define PLUG_LATENCY 0 // must equal celestial::BassProcessor::kLatencySamples (IIR oversampling: none)
#define PLUG_TYPE 0
#define PLUG_DOES_MIDI_IN 0
#define PLUG_DOES_MIDI_OUT 0
#define PLUG_DOES_MPE 0
#define PLUG_DOES_STATE_CHUNKS 0
#define PLUG_HAS_UI 1
#define PLUG_WIDTH 820
#define PLUG_HEIGHT 496
#define PLUG_FPS 60
#define PLUG_SHARED_RESOURCES 0
#define PLUG_HOST_RESIZE 0

#define AUV2_ENTRY CelestialBass_Entry
#define AUV2_ENTRY_STR "CelestialBass_Entry"
#define AUV2_FACTORY CelestialBass_Factory
#define AUV2_VIEW_CLASS CelestialBass_View
#define AUV2_VIEW_CLASS_STR "CelestialBass_View"

#define VST3_SUBCATEGORY "Fx|Distortion"

#define APP_NUM_CHANNELS 2
#define APP_N_VECTOR_WAIT 0
#define APP_MULT 1
#define APP_COPY_AUV3 0
#define APP_SIGNAL_VECTOR_SIZE 64

#define ROBOTO_FN "Roboto-Regular.ttf"
#define UNCIAL_FN "UncialAntiqua-Regular.ttf"
