#include <EGP/KeyCallbackRegistry.hpp>
#include <EGP/KeyboardState.hpp>
#include <gtest/gtest.h>

namespace {

using EGP::DataStructs::KeyCode;
using EGP::EventResult;
using EGP::KeyCallbackRegistry;
using EGP::KeyMask;

KeyMask makeKeyMask(KeyCode key) {
  KeyMask mask;
  mask.set(static_cast<std::size_t>(key), true);
  return mask;
}

TEST(KeyCallbackRegistryTest, KeyPressFiresOnlyOnPressedEdge) {
  KeyCallbackRegistry registry;
  int calls = 0;
  registry.onKeyPress(KeyCode::A,
                      [&] {
                        ++calls;
                        return EventResult::Handled;
                      });

  const KeyMask idle;
  const KeyMask aPressed = makeKeyMask(KeyCode::A);

  registry.update(aPressed, idle);
  EXPECT_EQ(calls, 1);

  // Holding the key must not re-trigger press callbacks.
  registry.update(aPressed, aPressed);
  EXPECT_EQ(calls, 1);
}

TEST(KeyCallbackRegistryTest, KeyPressStopsAtFirstHandledCallback) {
  KeyCallbackRegistry registry;
  int firstCalls = 0;
  int secondCalls = 0;
  registry.onKeyPress(KeyCode::A,
                      [&] {
                        ++firstCalls;
                        return EventResult::Handled;
                      });
  registry.onKeyPress(KeyCode::A,
                      [&] {
                        ++secondCalls;
                        return EventResult::Ignored;
                      });

  const KeyMask idle;
  const KeyMask aPressed = makeKeyMask(KeyCode::A);
  registry.update(aPressed, idle);

  EXPECT_EQ(firstCalls, 1);
  EXPECT_EQ(secondCalls, 0);
}

TEST(KeyCallbackRegistryTest, KeyPressContinuesWhenIgnored) {
  KeyCallbackRegistry registry;
  int ignoredCalls = 0;
  int handledCalls = 0;
  registry.onKeyPress(KeyCode::A,
                      [&] {
                        ++ignoredCalls;
                        return EventResult::Ignored;
                      });
  registry.onKeyPress(KeyCode::A,
                      [&] {
                        ++handledCalls;
                        return EventResult::Handled;
                      });

  registry.update(makeKeyMask(KeyCode::A), KeyMask{});
  EXPECT_EQ(ignoredCalls, 1);
  EXPECT_EQ(handledCalls, 1);
}

TEST(KeyCallbackRegistryTest, KeyHoldFiresEveryUpdateWhileHeld) {
  KeyCallbackRegistry registry;
  int holdCalls = 0;
  registry.onKeyHold(KeyCode::B,
                     [&] {
                       ++holdCalls;
                       return EventResult::Handled;
                     });

  const KeyMask idle;
  const KeyMask bPressed = makeKeyMask(KeyCode::B);

  registry.update(bPressed, idle);
  registry.update(bPressed, bPressed);
  registry.update(bPressed, bPressed);
  EXPECT_EQ(holdCalls, 3);

  registry.update(idle, bPressed);
  EXPECT_EQ(holdCalls, 3);
}

TEST(KeyCallbackRegistryTest, MaskPressFiresOnlyWhenAllKeysBecomeHeld) {
  KeyCallbackRegistry registry;
  constexpr KeyMask kAB = EGP::makeMask(KeyCode::A, KeyCode::B);

  int pressCalls = 0;
  registry.onKeyPress(kAB,
                      [&] {
                        ++pressCalls;
                        return EventResult::Handled;
                      });

  const KeyMask idle;
  const KeyMask aPressed = makeKeyMask(KeyCode::A);
  const KeyMask abPressed = makeKeyMask(KeyCode::A) | makeKeyMask(KeyCode::B);

  // Only A is down: the A+B mask must not fire yet.
  registry.update(aPressed, idle);
  EXPECT_EQ(pressCalls, 0);

  // A+B both down for the first time: fires once.
  registry.update(abPressed, aPressed);
  EXPECT_EQ(pressCalls, 1);

  // Still held: must not fire again.
  registry.update(abPressed, abPressed);
  EXPECT_EQ(pressCalls, 1);
}

TEST(KeyCallbackRegistryTest, MaskPressFiresOnSimultaneousTransition) {
  KeyCallbackRegistry registry;
  constexpr KeyMask kAB = EGP::makeMask(KeyCode::A, KeyCode::B);

  int pressCalls = 0;
  registry.onKeyPress(kAB,
                      [&] {
                        ++pressCalls;
                        return EventResult::Handled;
                      });

  const KeyMask abPressed = makeKeyMask(KeyCode::A) | makeKeyMask(KeyCode::B);

  registry.update(abPressed, KeyMask{});
  EXPECT_EQ(pressCalls, 1);
}

TEST(KeyCallbackRegistryTest, MaskHoldFiresWhileAllKeysAreHeld) {
  KeyCallbackRegistry registry;
  constexpr KeyMask kAB = EGP::makeMask(KeyCode::A, KeyCode::B);

  int holdCalls = 0;
  registry.onKeyHold(kAB,
                     [&] {
                       ++holdCalls;
                       return EventResult::Handled;
                     });

  const KeyMask aPressed = makeKeyMask(KeyCode::A);
  const KeyMask abPressed = makeKeyMask(KeyCode::A) | makeKeyMask(KeyCode::B);

  registry.update(aPressed, KeyMask{});
  EXPECT_EQ(holdCalls, 0);

  registry.update(abPressed, aPressed);
  EXPECT_EQ(holdCalls, 1);

  registry.update(abPressed, abPressed);
  EXPECT_EQ(holdCalls, 2);
}

TEST(KeyCallbackRegistryTest, NoCallbacksRegisteredIsSafe) {
  KeyCallbackRegistry registry;
  registry.update(makeKeyMask(KeyCode::A), KeyMask{});
}

}  // namespace
