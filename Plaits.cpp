#include "daisy_patch_sm.h"
#include "plaits/dsp/voice.h"
#include "util/PersistentStorage.h"
#include "panel.h"
#include "trigger_outs.h"

using namespace daisy;
using namespace patch_sm;

DaisyPatchSM hw;

plaits::Voice voice = {};
plaits::Patch patch = {};
plaits::Modulations modulations = {};
alignas(float) char shared_buffer[16384] = {};

constexpr size_t kBlockSize = 16;
plaits::Voice::Frame outputPlaits[kBlockSize];


Switch button;
Switch toggle;

Panel panel;
TriggerOuts trigger_outs;
PersistentStorage<Settings> storage(hw.qspi);

// Its own 64K sector near the top of the 8 MB flash, clear of the program
// (0x040000) and of the settings used by Eight4aWish's Joy and Wish.
constexpr uint32_t kSettingsOffset = 0x7F0000;
constexpr float kLedVolts = 4.f;
constexpr float kGateVolts = 5.f;

// B8 reads low (Switch's default "pressed") with the toggle up.
bool ButtonDown() { return button.RawState(); }
bool ToggleUp() { return toggle.RawState(); }

void AudioCallback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t size) {

	hw.ProcessAllControls();

	const uint32_t now = System::GetNow();
	panel.Process(ButtonDown(), ToggleUp(), now);
	// Not remembered at power-off: a clock here would wear out the flash.
	if (hw.gate_in_2.Trig()) panel.NextEngine();
	patch.engine = panel.engine;

	const bool trig_in = hw.gate_in_1.State();
	trigger_outs.Process(trig_in);
	hw.WriteCvOut(CV_OUT_1, trigger_outs.copy ? kGateVolts : 0.f);
	hw.gate_out_1.Write(trigger_outs.x2);
	hw.gate_out_2.Write(trigger_outs.x3);
	hw.WriteCvOut(CV_OUT_2, panel.Led(now, trigger_outs.led) ? kLedVolts : 0.f);

	// Four octaves, C2 to C6, with C4 at noon.
	float pitch = hw.GetAdcValue(CV_1) * 4.f - 2.f;

	patch.note = 60.f + pitch * 12.f;
	patch.harmonics = hw.GetAdcValue(CV_2);
	// CV_7 and CV_8 are added to the knobs here. Going through Plaits' own
	// timbre_patched input would switch off the chiptune engine's envelope.
	// Voice limits the sums to 0..1.
	patch.timbre = hw.GetAdcValue(CV_3) + hw.GetAdcValue(CV_7);
	patch.morph = hw.GetAdcValue(CV_4) + hw.GetAdcValue(CV_8);
	patch.lpg_colour = 0.5f;
	patch.decay = 0.5f;
	patch.frequency_modulation_amount = 0.f;
	patch.timbre_modulation_amount = 0.f;
	patch.morph_modulation_amount = 0.f;

	modulations.note = hw.GetAdcValue(CV_5) * 60.f;

	modulations.harmonics = hw.GetAdcValue(CV_6);

	if (panel.trig) {
		modulations.trigger = 5.f * trig_in;
		modulations.trigger_patched = true;
	}
	else {
		modulations.trigger = 0.f;
		modulations.trigger_patched = false;
	}

	voice.Render(patch, modulations, outputPlaits, kBlockSize);

	for (size_t i = 0; i < size; i++) {
		OUT_L[i] = outputPlaits[i].out / 32768.f;
		OUT_R[i] = outputPlaits[i].aux / 32768.f;
	}
}


int main(void) {
	hw.Init();
	hw.SetAudioBlockSize(kBlockSize); // number of samples handled per callback
	hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
	button.Init(hw.B7);
	toggle.Init(hw.B8);

	modulations.engine = 0;

	stmlib::BufferAllocator allocator(shared_buffer, sizeof(shared_buffer));
	voice.Init(&allocator);

	storage.Init(Settings{kMagic, {}, 0}, kSettingsOffset);
	System::Delay(20); // let the switch inputs settle
	panel.Init(storage.GetSettings(), voice.GetNumEngines(), ButtonDown(), ToggleUp());
	patch.engine = panel.engine;

	hw.StartAudio(AudioCallback);

	while (1) {
		// Flash writes are slow, so they happen here and not in the audio callback.
		__disable_irq();
		const bool save = panel.save_request;
		const Settings copy = panel.settings;
		panel.save_request = false;
		__enable_irq();
		if (save) {
			storage.GetSettings() = copy;
			storage.Save();
		}
		System::Delay(5);
	}
}
