#include <exception>
#include <iostream>
#include <stdexcept>
#include <cstdlib>
#include <EGP/Engine.hpp>
#include <EGP/KeyCode.hpp>
int main() {
  try {
    EGP::Engine engine;
    engine.onUIKeyPress(EGP::KeyCode::A,[&]() -> EGP::EventResult {
      std::cout << "A key pressed in UI mode." << std::endl;
      return EGP::EventResult::Handled;
    });
    engine.onUIKeyPress(EGP::KeyCode::B,[&]() -> EGP::EventResult {
      std::cout << "B key pressed in UI mode." << std::endl;
      return EGP::EventResult::Handled;
    });
    engine.loop();
  } catch (std::exception& error) {
    std::cerr << "Exception: " << error.what() << std::endl;
    return EXIT_FAILURE;
  }
    catch (...) {
    std::cerr << "Unknown Exception." << std::endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
