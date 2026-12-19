if(NOT DEFINED ENV{LLVM_MINGW_ROOT} OR "$ENV{LLVM_MINGW_ROOT}" STREQUAL "")
    message(
        FATAL_ERROR
        "Set LLVM_MINGW_ROOT to the llvm-mingw installation directory."
    )
endif()

file(TO_CMAKE_PATH "$ENV{LLVM_MINGW_ROOT}" LLVM_MINGW_ROOT)
set(LLVM_MINGW_BIN "${LLVM_MINGW_ROOT}/bin")

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER "${LLVM_MINGW_BIN}/x86_64-w64-mingw32-clang.exe")
set(CMAKE_CXX_COMPILER "${LLVM_MINGW_BIN}/x86_64-w64-mingw32-clang++.exe")
set(CMAKE_RC_COMPILER "${LLVM_MINGW_BIN}/x86_64-w64-mingw32-windres.exe")
set(CMAKE_AR "${LLVM_MINGW_BIN}/x86_64-w64-mingw32-llvm-ar.exe")
set(CMAKE_RANLIB "${LLVM_MINGW_BIN}/x86_64-w64-mingw32-llvm-ranlib.exe")
set(CMAKE_C_COMPILER_TARGET x86_64-w64-windows-gnu)
set(CMAKE_CXX_COMPILER_TARGET x86_64-w64-windows-gnu)
