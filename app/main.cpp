#include <EGP/DataStructs/KeyCode.hpp>
#include <EGP/Engine.hpp>
#include <EGP/KeyboardState.hpp>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <print>
#include <stdexcept>
int main() {
  try {
    EGP::Engine engine;
    engine.getConfig().setWindowWidth(800).setWindowHeight(600);

    engine.onUIKeyPress(EGP::makeMask(EGP::DataStructs::KeyCode::A,
                                      EGP::DataStructs::KeyCode::B),
                        [&] {
                          std::println(std::cerr,
                                       "A and B keys pressed in UI mode.");
                          return EGP::EventResult::Handled;
                        });

    engine.onUIKeyHold(EGP::DataStructs::KeyCode::B, [&] {
      static bool first_time = true;
      if (first_time) {
        std::println(std::cerr, "B key held in UI mode.");
        first_time = false;
      }
      return EGP::EventResult::Handled;
    });

    return engine.run();
  } catch (std::exception& error) {
    std::cerr << "Exception: " << error.what() << std::endl;
    return EXIT_FAILURE;
  } catch (...) {
    std::cerr << "Unknown Exception." << std::endl;
    return EXIT_FAILURE;
  }
}
