#ifndef SPECTATOR_THROW_ERRORS
#define SPECTATOR_THROW_ERRORS

namespace spectator {

// A string throws an out_of_range, but an out_of_range has a string inside. Neither can
// go first! So we only announce these functions here. Their bodies are in <stdexcept>,
// which comes after string.
[[noreturn]] void throwOutOfRange(const char *message);
[[noreturn]] void throwLengthError(const char *message);
[[noreturn]] void throwInvalidArgument(const char *message);

} // close namespace spectator

#endif
