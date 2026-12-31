// Panel logic for PlaitsPatchInit: B7 button, B8 toggle, front LED, two presets.
// No hardware dependencies, so it can be tested on a computer (test_panel.cpp).
//
//   Tap B7 (under 1 s)                        next sound
//   Hold B7, flip toggle, release             load preset UP / DOWN
//   Hold B7 4 s (LED blinks), flip, release   save to preset UP / DOWN
//   Flip the toggle on its own                switch TRIG / DRONE
#pragma once
#include <cstdint>

struct Preset {
	uint8_t engine;
	uint8_t trig;
	uint8_t valid;
	uint8_t pad;
};

struct Settings {
	uint32_t magic;
	Preset preset[2]; // 0 = UP, 1 = DOWN
	uint32_t last_engine;

	bool operator!=(const Settings& o) const {
		if (magic != o.magic || last_engine != o.last_engine) return true;
		for (int i = 0; i < 2; i++) {
			const Preset &a = preset[i], &b = o.preset[i];
			if (a.engine != b.engine || a.trig != b.trig || a.valid != b.valid) return true;
		}
		return false;
	}
};

constexpr uint32_t kMagic = 0x504C5031; // "PLP1"

// Anything unexpected in flash becomes a safe value.
inline void Sanitize(Settings& s, int num_engines) {
	if (s.magic != kMagic) s = Settings{kMagic, {}, 0};
	if (s.last_engine >= uint32_t(num_engines)) s.last_engine = 0;
	for (auto& p : s.preset)
		if (p.valid != 1 || p.engine >= num_engines) p = Preset{};
}

// Accepts a new level only after 8 ms without change.
class Debouncer {
public:
	void Init(bool level) { state_ = raw_ = level; since_ = 0; }
	bool Process(bool raw, uint32_t now) {
		if (raw != raw_) { raw_ = raw; since_ = now; }
		if (raw_ != state_ && now - since_ >= 8) state_ = raw_;
		return state_;
	}
private:
	bool state_ = false, raw_ = false;
	uint32_t since_ = 0;
};

class Panel {
public:
	static constexpr uint32_t kTapMs = 1000, kArmMs = 4000, kAutosaveMs = 3000;

	Settings settings;
	int engine = 0;
	bool trig = false;

	void Init(const Settings& stored, int num_engines, bool button_raw, bool up_raw) {
		settings = stored;
		num_engines_ = num_engines;
		Sanitize(settings, num_engines);
		engine = settings.last_engine;
		button_.Init(button_raw);
		toggle_.Init(up_raw);
		held_ = button_raw;
		ignore_ = button_raw; // held while powering on: wait for a release
		up_ = up_raw;
		trig = up_raw;
	}

	void NextEngine() { engine = (engine + 1) % num_engines_; }

	void Process(bool button_raw, bool up_raw, uint32_t now) {
		const bool b = button_.Process(button_raw, now);
		const bool up = toggle_.Process(up_raw, now);

		if (b && !held_) {
			pressed_at_ = now;
			moved_ = armed_ = false;
		}
		if (up != up_) {
			up_ = up;
			if (b && !ignore_) moved_ = true;
			else if (!b) trig = !trig;
		}
		if (b && !ignore_ && !moved_ && now - pressed_at_ >= kArmMs) armed_ = true;

		if (!b && held_) {
			if (!ignore_) Release(now);
			ignore_ = moved_ = armed_ = false;
		}
		held_ = b;

		if (autosave_ && now - autosave_from_ >= kAutosaveMs) {
			autosave_ = false;
			settings.last_engine = autosave_engine_;
			save_request = true;
		}
	}

	// Shows TRIG in, except while the panel has something to say. Its messages
	// start with a dark gap so they stand out from the trigger blinks.
	bool Led(uint32_t now, bool trig_led) const {
		if (armed_) return (now / 125) & 1;
		const uint32_t t = now - led_from_;
		switch (led_) {
			case LOADED: if (t < 700) return t >= 150 && t < 550; break;
			case SAVED: if (t < 1800) return t >= 150 && t < 1650; break;
			case EMPTY: if (t < 900) return t >= 150 && t < 750 && !(((t - 150) / 100) & 1); break;
			default: break;
		}
		return trig_led;
	}

	bool save_request = false;

private:
	enum LedEvent { NONE, LOADED, SAVED, EMPTY };

	void Release(uint32_t now) {
		if (moved_) {
			Preset& p = settings.preset[up_ ? 0 : 1];
			if (armed_) {
				p = Preset{uint8_t(engine), uint8_t(trig), 1, 0};
				settings.last_engine = engine;
				autosave_ = false;
				save_request = true;
				Event(SAVED, now);
			} else if (p.valid) {
				engine = p.engine;
				trig = p.trig;
				Autosave(now);
				Event(LOADED, now);
			} else {
				Event(EMPTY, now);
			}
		} else if (!armed_ && now - pressed_at_ < kTapMs) {
			NextEngine();
			Autosave(now);
		}
	}
	void Autosave(uint32_t now) { autosave_ = true; autosave_from_ = now; autosave_engine_ = engine; }
	void Event(LedEvent e, uint32_t now) { led_ = e; led_from_ = now; }

	Debouncer button_, toggle_;
	int num_engines_ = 1, autosave_engine_ = 0;
	bool held_ = false, ignore_ = false, moved_ = false, armed_ = false, up_ = false, autosave_ = false;
	uint32_t pressed_at_ = 0, autosave_from_ = 0, led_from_ = 0;
	LedEvent led_ = NONE;
};
