#include <EGP/KeyboardState.hpp>
#include <gtest/gtest.h>
#include <stdexcept>

namespace {

using EGP::DataStructs::KeyCode;
using EGP::KeyMask;
using EGP::KeyboardState;

TEST(KeyboardStateTest, SetAndIsPressed) {
  KeyboardState state;
  EXPECT_FALSE(state.isPressed(KeyCode::A));
  EXPECT_EQ(state.pressedCount(), 0u);

  state.set(KeyCode::A, true);
  EXPECT_TRUE(state.isPressed(KeyCode::A));
  EXPECT_FALSE(state.isPressed(KeyCode::B));
  EXPECT_EQ(state.pressedCount(), 1u);

  state.set(KeyCode::A, true);
  EXPECT_EQ(state.pressedCount(), 1u);

  state.set(KeyCode::A, false);
  EXPECT_FALSE(state.isPressed(KeyCode::A));
  EXPECT_EQ(state.pressedCount(), 0u);
}

TEST(KeyboardStateTest, OutOfRangeKeysAreIgnored) {
  KeyboardState state;
  state.set(KeyCode::Unknown, true);
  EXPECT_FALSE(state.isPressed(KeyCode::Unknown));
  EXPECT_EQ(state.pressedCount(), 0u);
}

TEST(KeyboardStateTest, ClearResetsAllKeys) {
  KeyboardState state;
  state.set(KeyCode::A, true);
  state.set(KeyCode::B, true);
  EXPECT_EQ(state.pressedCount(), 2u);

  state.clear();
  EXPECT_EQ(state.pressedCount(), 0u);
  EXPECT_FALSE(state.isPressed(KeyCode::A));
  EXPECT_FALSE(state.isPressed(KeyCode::B));
}

TEST(KeyboardStateTest, BitsExposePressedSet) {
  KeyboardState state;
  state.set(KeyCode::A, true);
  EXPECT_TRUE(state.bits().test(static_cast<std::size_t>(KeyCode::A)));
  EXPECT_FALSE(state.bits().test(static_cast<std::size_t>(KeyCode::B)));
}

TEST(KeyboardStateTest, MakeMaskRuntimeBuildsMask) {
  const KeyMask mask =
      EGP::makeMaskRuntime(KeyCode::A, KeyCode::B, KeyCode::C);
  EXPECT_TRUE(mask.test(static_cast<std::size_t>(KeyCode::A)));
  EXPECT_TRUE(mask.test(static_cast<std::size_t>(KeyCode::B)));
  EXPECT_TRUE(mask.test(static_cast<std::size_t>(KeyCode::C)));
  EXPECT_EQ(mask.count(), 3u);
}

TEST(KeyboardStateTest, MakeMaskRuntimeRejectsDuplicates) {
  EXPECT_THROW(EGP::makeMaskRuntime(KeyCode::A, KeyCode::A),
               std::invalid_argument);
}

TEST(KeyboardStateTest, MakeMaskRuntimeIgnoresUnknownKey) {
  const KeyMask mask = EGP::makeMaskRuntime(KeyCode::Unknown, KeyCode::A);
  EXPECT_TRUE(mask.test(static_cast<std::size_t>(KeyCode::A)));
  EXPECT_EQ(mask.count(), 1u);
}

TEST(KeyboardStateTest, MakeMaskMatchesRuntimeMask) {
  constexpr KeyMask mask = EGP::makeMask(KeyCode::A, KeyCode::B);
  EXPECT_TRUE(mask.test(static_cast<std::size_t>(KeyCode::A)));
  EXPECT_TRUE(mask.test(static_cast<std::size_t>(KeyCode::B)));
  EXPECT_EQ(mask.count(), 2u);
}

TEST(KeyboardStateTest, MaskHashIsStableForEqualMasks) {
  const EGP::MaskHash hash;
  constexpr KeyMask kAB = EGP::makeMask(KeyCode::A, KeyCode::B);
  const KeyMask sameKeys = EGP::makeMaskRuntime(KeyCode::A, KeyCode::B);

  EXPECT_EQ(hash(kAB), hash(sameKeys));
}

}  // namespace
