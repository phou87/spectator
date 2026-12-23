#ifndef SPECTATOR_THROW_ERRORS
#define SPECTATOR_THROW_ERRORS

namespace spectator {

// <string> has to throw an out_of_range, but out_of_range has a string inside
// it. Neither can go first! The way out is to only announce these functions
// here. Their bodies are in <stdexcept>, which comes after string.
[[noreturn]] void throwOutOfRange(const char *message);
[[noreturn]] void throwLengthError(const char *message);
[[noreturn]] void throwInvalidArgument(const char *message);

} // close namespace spectator

#endif
