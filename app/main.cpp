#include <EGP/DataStructs/KeyCode.hpp>
#include <EGP/Engine.hpp>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
int main() {
  try {
    EGP::Engine engine;

    engine.onUIKeyPress(EGP::DataStructs::KeyCode::A, [&] -> EGP::EventResult {
      std::cout << "A key pressed in UI mode." << std::endl;
      return EGP::EventResult::Handled;
    });

    engine.onUIKeyPress(EGP::DataStructs::KeyCode::B, [&] -> EGP::EventResult {
      std::cout << "B key pressed in UI mode." << std::endl;
      return EGP::EventResult::Handled;
    });

    engine.run();
  } catch (std::exception& error) {
    std::cerr << "Exception: " << error.what() << std::endl;
    return EXIT_FAILURE;
  } catch (...) {
    std::cerr << "Unknown Exception." << std::endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
