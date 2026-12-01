#include <vector>

#include "MagicBall.h"
#include "test_utils.h"

using namespace magicball;

namespace {

// Shows the first answer from a tap at t.
Ball shown(uint32_t t) {
  Ball b(42);
  b.ask(t);
  b.update(t);
  b.update(t + kRiseMs);
  return b;
}

// Asks n questions, each gapMs after the answer before showed, at the hour. Returns the texts.
std::vector<int> askMany(Ball& b, int n, uint32_t gapMs, int hour) {
  b.setHour(hour);
  std::vector<int> out;
  uint32_t t = 0;
  for (int i = 0; i < n; ++i) {
    b.ask(t);
    b.update(t + kSinkMs);
    out.push_back(b.answer());
    t += kSinkMs + kRiseMs;
    b.update(t);
    t += gapMs;
  }
  return out;
}

}  // namespace

int main() {
  TestUtils::TestRunner runner("Magic ball");

  {
    Ball b(7);
    runner.expectNear(0, b.update(0), 0, "an empty ball shows nothing");
    runner.expectEq(-1, b.answer(), "no answer before the first question");
    b.ask(1000);
    runner.expectTrue(b.moving(), "a tap starts the answer");
    runner.expectNear(0, b.update(1000), 0, "an empty ball has nothing to sink, so the answer rises at once");
    const int a = b.answer();
    runner.expectTrue(a >= 0 && a < kAnswers, "the answer is in range");
    b.ask(1200);
    runner.expectNear(0.5, b.update(1000 + kRiseMs / 2), 0.01, "a tap during the rise has no effect");
    runner.expectEq(a, b.answer(), "a tap during the rise keeps the answer");
    runner.expectNear(1, b.update(1000 + kRiseMs), 0, "the answer shows after the rise");
    runner.expectFalse(b.moving(), "a shown answer stays");
  }

  {
    Ball b = shown(0);
    const int old = b.answer();
    const uint32_t t = 5000;
    b.ask(t);
    runner.expectNear(0.5, b.update(t + kSinkMs / 2), 0.01, "a tap sinks the shown answer");
    runner.expectEq(old, b.answer(), "the old answer sinks");
    runner.expectNear(0, b.update(t + kSinkMs), 0, "after the sink the new answer rises at once");
    runner.expectTrue(b.answer() != old, "the new answer differs");
  }

  {
    Ball b(1);
    const std::vector<int> a = askMany(b, 4000, kSoonMs, -1);
    int count[kAnswers] = {};
    bool usual = true, repeat = false;
    for (size_t i = 0; i < a.size(); ++i) {
      usual = usual && a[i] >= 0 && a[i] < kAnswers;
      if (!usual) break;
      ++count[a[i]];
      for (size_t j = i >= kRecent ? i - kRecent : 0; j < i; ++j) repeat = repeat || a[j] == a[i];
    }
    runner.expectTrue(usual, "a question long after the answer gets a usual answer");
    runner.expectFalse(repeat, "an answer does not come again within 8 answers");
    bool even = true;
    for (int c : count) even = even && c > 70 && c < 130;
    runner.expectTrue(even, "each answer comes about equally often");
  }

  {
    Ball b(5);
    const std::vector<int> a = askMany(b, 3000, 1000, 12);
    int grumbles = 0;
    bool known = true, twice = false;
    for (size_t i = 0; i < a.size(); ++i) {
      known = known && a[i] >= 0 && a[i] < kAnswers + kGrumbles;
      grumbles += a[i] >= kAnswers;
      twice = twice || (i > 0 && a[i] >= kAnswers && a[i - 1] >= kAnswers);
    }
    runner.expectTrue(known, "at noon no time answers come");
    runner.expectFalse(twice, "a grumble never follows a grumble");
    // One time in three, but never after a grumble: 1 of 4.
    runner.expectNear(0.25, static_cast<double>(grumbles) / a.size(), 0.05, "a soon question gets a grumble at times");
  }

  for (int hour : {23, 3, 7}) {
    Ball b(9);
    const std::vector<int> a = askMany(b, 3000, kSoonMs, hour);
    const bool night = hour != 7;
    const int first = kAnswers + kGrumbles + (night ? 0 : kNights), last = first + (night ? kNights : kMornings);
    int times = 0;
    bool right = true;
    for (int x : a) {
      const bool time = x >= kAnswers;
      right = right && (!time || (x >= first && x < last));
      times += time;
    }
    runner.expectTrue(right, "only the time answers of the hour come");
    // One time in five, but never after a time answer: 1 of 6.
    runner.expectNear(1.0 / 6, static_cast<double>(times) / a.size(), 0.04, "a time answer comes at times");
  }

  {
    Ball b = shown(0);
    const int old = b.answer();
    uint32_t t = 2000;
    runner.expectFalse(b.sample(1.0f, t), "1 g at rest is no jolt");
    runner.expectFalse(b.sample(2.0f, t), "one jolt is no shake");
    runner.expectNear(1, b.update(t), 0, "one jolt keeps the answer");
    runner.expectFalse(b.sample(2.0f, t + kPairMs + 1), "two jolts far apart are no shake");
    t += 2 * kPairMs;
    runner.expectTrue(b.sample(0.2f, t), "a second jolt soon after the first is a shake");
    for (int i = 1; i <= 10; ++i) runner.expectTrue(b.sample(2.5f, t + i * 100), "the shake goes on");
    const uint32_t last = t + 1000;
    runner.expectNear(0, b.update(last), 0, "the answer sinks during the shake");
    runner.expectEq(old, b.answer(), "no new answer during the shake");
    runner.expectNear(0, b.update(last + kQuietMs - 1), 0, "the answer waits for a still device");
    b.update(last + kQuietMs);
    runner.expectTrue(b.answer() != old, "a new answer rises after the shake");
    runner.expectNear(1, b.update(last + kQuietMs + kRiseMs), 0, "the new answer shows");
  }

  {
    Ball b = shown(0);
    const uint32_t t = 3000;
    b.ask(t);
    b.update(t + kSinkMs);
    const uint32_t s = t + kSinkMs + kRiseMs / 2;
    b.sample(2.0f, s);
    b.sample(2.0f, s + 50);
    const double from = 0.5 + 50.0 / kRiseMs;
    runner.expectNear(from, b.update(s + 50), 0.01, "a shake stops a rising answer where it is");
    runner.expectNear(from - 0.25, b.update(s + 50 + kSinkMs / 4), 0.01, "then the answer sinks from there");
  }

  {
    Ball b = shown(0);
    b.settle();
    for (int i = 0; i < kSkipSamples; ++i)
      runner.expectFalse(b.sample(3.0f, 1000 + i * 50), "a start sample is ignored");
    runner.expectFalse(b.sample(3.0f, 1200), "the first jolt after the start is no shake");
    runner.expectNear(1, b.update(1200), 0, "the start samples keep the answer");
    runner.expectTrue(b.sample(3.0f, 1250), "a shake after the start samples works");
  }

  {
    Ball b(3);
    b.sample(2.0f, 1000);
    b.sample(2.0f, 1050);
    b.update(1050 + kQuietMs - 1);
    runner.expectTrue(b.sample(2.0f, 1050 + kQuietMs), "a jolt at the end of the wait is still part of the shake");
    runner.expectEq(-1, b.answer(), "a jolt at the end of the wait gives no answer during the shake");
    b.update(1050 + 2 * kQuietMs - 1);
    runner.expectEq(-1, b.answer(), "the answer waits for the last jolt");
    b.update(1050 + 2 * kQuietMs);
    runner.expectTrue(b.answer() >= 0, "the answer rises after the last jolt");
  }

  {
    Ball b = shown(0);
    const int old = b.answer();
    b.ask(5000);
    runner.expectFalse(b.sample(2.0f, 5100), "one jolt during the sink is no shake");
    b.update(5100 + kQuietMs - 1);
    runner.expectEq(old, b.answer(), "one jolt during the sink delays the new answer");
    b.update(5100 + kQuietMs);
    runner.expectTrue(b.answer() != old, "the new answer rises after the jolt");
  }

  return runner.exitCode();
}
