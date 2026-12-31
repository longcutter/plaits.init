// Trigger outputs derived from TRIG in: a copy, x2 and x3.
// Time is counted in audio blocks. No hardware dependencies.
#pragma once
#include <cstdint>

// On each trigger, plays one pulse right away and fits the remaining N - 1
// evenly into the time the previous two triggers were apart. A new trigger
// always restarts the pattern, so it stays locked to the input.
class Multiplier {
public:
	Multiplier(uint32_t n, uint32_t pulse) : n_(n), pulse_(pulse) {}

	bool Process(bool rising, uint32_t period) {
		if (rising) {
			elapsed_ = 0;
			period_ = period;
			index_ = 0;
			Fire();
		} else if (elapsed_ < 0xffffffffu) {
			++elapsed_;
		}
		// period 0 = spacing not known yet: only the first pulse
		if (period_ && index_ + 1 < n_ && elapsed_ >= period_ * (index_ + 1) / n_) {
			++index_;
			Fire();
		}
		if (left_ == 0) return false;
		--left_;
		return true;
	}

private:
	void Fire() {
		left_ = pulse_;
		// Leave a gap between pulses when they come fast.
		if (period_ && left_ > period_ / n_ / 2) left_ = period_ / n_ / 2;
		if (left_ == 0) left_ = 1;
	}
	uint32_t n_, pulse_;
	uint32_t period_ = 0, elapsed_ = 0, index_ = 0, left_ = 0;
};

class TriggerOuts {
public:
	static constexpr uint32_t kBlocksPerSecond = 3000; // 48 kHz / 16
	static constexpr uint32_t kPulse = kBlocksPerSecond / 100;    // 10 ms
	static constexpr uint32_t kLed = kBlocksPerSecond * 6 / 100;  // 60 ms
	static constexpr uint32_t kTimeout = kBlocksPerSecond * 10;   // 10 s

	bool copy = false, x2 = false, x3 = false, led = false;

	void Process(bool gate) {
		const bool rising = gate && !copy;
		copy = gate;
		if (since_ <= kTimeout) ++since_;
		uint32_t period = 0;
		if (rising) {
			period = since_ > kTimeout ? 0 : since_;
			since_ = 0;
			led_left_ = kLed;
		}
		x2 = x2_.Process(rising, period);
		x3 = x3_.Process(rising, period);
		led = gate || led_left_ > 0;
		if (led_left_) --led_left_;
	}

private:
	Multiplier x2_{2, kPulse}, x3_{3, kPulse};
	uint32_t since_ = kTimeout + 1, led_left_ = 0;
};
