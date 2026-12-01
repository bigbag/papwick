#include "MagicBall.h"

#include <cmath>

namespace magicball {

void Ball::ask(uint32_t now) {
  const float v = update(now);
  if (moving()) return;
  sink(v, now);
  quiet_ = now - kQuietMs;
}

bool Ball::sample(float g, uint32_t now) {
  if (skip_ > 0) {
    --skip_;
    return false;
  }
  if (std::fabs(g - 1) <= kJolt) return false;
  // Each jolt delays a new answer, also a jolt that is not part of a shake.
  quiet_ = now;
  const bool shake = haveJolt_ && now - lastJolt_ <= kPairMs;
  haveJolt_ = true;
  lastJolt_ = now;
  if (!shake) return false;
  const float v = update(now);
  if (phase_ != Phase::Sink && phase_ != Phase::Wait) sink(v, now);
  return true;
}

float Ball::update(uint32_t now) {
  if (phase_ == Phase::Sink) {
    const float v = from_ - static_cast<float>(now - since_) / kSinkMs;
    if (v > 0) return v;
    phase_ = Phase::Wait;
  }
  if (phase_ == Phase::Wait) {
    if (now - quiet_ < kQuietMs) return 0;
    answer_ = next();
    phase_ = Phase::Rise;
    since_ = now;
  }
  if (phase_ == Phase::Rise) {
    const float v = static_cast<float>(now - since_) / kRiseMs;
    if (v < 1) return v;
    phase_ = Phase::Shown;
    shownAt_ = now;
  }
  return phase_ == Phase::Shown ? 1 : 0;
}

// A rising answer sinks from where it is. A question during the rise is also soon.
void Ball::sink(float from, uint32_t now) {
  soon_ = answer_ >= 0 && (phase_ != Phase::Shown || now - shownAt_ < kSoonMs);
  from_ = from;
  since_ = now;
  phase_ = Phase::Sink;
}

uint32_t Ball::random() {
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

int Ball::next() {
  if (answer_ < kAnswers) {
    if (soon_ && random() % kGrumbleOdds == 0) return kAnswers + static_cast<int>(random() % kGrumbles);
    const bool night = hour_ >= 23 || (hour_ >= 0 && hour_ < 5), morning = hour_ >= 6 && hour_ < 9;
    if ((night || morning) && random() % kTimeOdds == 0) {
      const int first = kAnswers + kGrumbles + (night ? 0 : kNights);
      return first + static_cast<int>(random() % (night ? kNights : kMornings));
    }
  }
  bool used[kAnswers] = {};
  int free = kAnswers;
  for (int r : recent_) {
    if (r > 0) {
      used[r - 1] = true;
      --free;
    }
  }
  // The k-th answer that is not used.
  int k = static_cast<int>(random() % free);
  int a = 0;
  while (used[a] || k-- > 0) ++a;
  recent_[recentPos_] = a + 1;
  recentPos_ = (recentPos_ + 1) % kRecent;
  return a;
}

}  // namespace magicball
