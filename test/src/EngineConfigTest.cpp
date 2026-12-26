#include <EGP/Engine.hpp>
#include <gtest/gtest.h>

namespace {

TEST(EngineConfigTest, HasSensibleDefaults) {
  const EGP::EngineConfig config;
  EXPECT_EQ(config.applicationName, "EGP Application");
  EXPECT_EQ(config.windowWidth, 800u);
  EXPECT_EQ(config.windowHeight, 600u);
}

TEST(EngineConfigTest, SettersAreChainable) {
  EGP::EngineConfig config;
  config.setApplicationName("Demo").setWindowWidth(1280).setWindowHeight(720);

  EXPECT_EQ(config.applicationName, "Demo");
  EXPECT_EQ(config.windowWidth, 1280u);
  EXPECT_EQ(config.windowHeight, 720u);
}

}  // namespace
