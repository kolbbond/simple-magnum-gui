# Fails unless PNG exists and is non-empty; the app's exit code alone doesn't prove a write.
if(NOT EXISTS "${PNG}")
    message(FATAL_ERROR "screenshot ${PNG} was not written")
endif()
file(SIZE "${PNG}" _size)
if(_size EQUAL 0)
    message(FATAL_ERROR "screenshot ${PNG} is empty")
endif()
message(STATUS "screenshot ${PNG}: ${_size} bytes")
