#pragma once

#include <cstdint>

// The magic ball. A shake, a tap or green sinks the answer. A new answer rises when the device is still.
namespace magicball {

// Answers 0..19 say yes, 20..29 say maybe, 30..39 say no.
constexpr int kAnswers = 40;
// The grumbles follow the answers. The ball grumbles at times when the user asks again soon.
constexpr int kGrumbles = 5;
// An answer does not come again while it is one of the last kRecent answers.
constexpr int kRecent = 8;
// A question less than kSoonMs after the answer showed gets a grumble one time in kGrumbleOdds.
constexpr uint32_t kSoonMs = 10000;
constexpr uint32_t kGrumbleOdds = 3;
// The time answers follow the grumbles: kNights for the night (23:00 to 4:59), then kMornings for the morning
// (6:00 to 8:59). At these hours an answer is a time answer one time in kTimeOdds.
constexpr int kNights = 2, kMornings = 2;
constexpr uint32_t kTimeOdds = 5;
// A grumble or a time answer never follows a grumble or a time answer.
constexpr int kTexts = kAnswers + kGrumbles + kNights + kMornings;
// A sample further than kJolt from 1 g is a jolt. Two jolts in kPairMs are a shake.
constexpr float kJolt = 0.7f;
constexpr uint32_t kPairMs = 600;
// The new answer rises kQuietMs after the last jolt.
constexpr uint32_t kQuietMs = 400, kSinkMs = 300, kRiseMs = 900;
// The first samples after the sensor starts can be wrong.
constexpr int kSkipSamples = 3;

class Ball {
 public:
  explicit Ball(uint32_t seed) : rng_(seed ? seed : 1) {}
  // A tap or green. It has no effect while an answer sinks or rises.
  void ask(uint32_t now);
  // A sample of the acceleration size in g. Returns true when the sample is part of a shake.
  bool sample(float g, uint32_t now);
  // Ignores the next kSkipSamples samples. Call it after the sensor starts.
  void settle() { skip_ = kSkipSamples; }
  // The local hour 0..23 for the time answers, or -1 when the clock is not valid.
  void setHour(int hour) { hour_ = hour; }
  // Moves the animation to now. Returns the visibility of the answer: 0 is hidden, 1 is fully visible.
  float update(uint32_t now);
  // The text 0..kTexts - 1, or -1 before the first answer.
  int answer() const { return answer_; }
  bool moving() const { return phase_ == Phase::Sink || phase_ == Phase::Wait || phase_ == Phase::Rise; }

 private:
  enum class Phase : uint8_t { Empty, Sink, Wait, Rise, Shown };

  void sink(float from, uint32_t now);
  uint32_t random();
  int next();

  Phase phase_ = Phase::Empty;
  uint32_t rng_, since_ = 0, quiet_ = 0, lastJolt_ = 0, shownAt_ = 0;
  float from_ = 0;
  int answer_ = -1, skip_ = 0, hour_ = -1, recentPos_ = 0;
  // Each one holds an answer plus 1. 0 is empty.
  int recent_[kRecent] = {};
  bool haveJolt_ = false, soon_ = false;
};

}  // namespace magicball
