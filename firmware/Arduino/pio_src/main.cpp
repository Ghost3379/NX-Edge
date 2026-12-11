// PlatformIO entry wrapper so `pio run` can compile the Arduino `.ino` examples
// directly without duplicating code or polluting `src/` for Arduino IDE users.

#if defined(NX_EXAMPLE_QUICKSTART)
  #include "../examples/BasicQuickstart/BasicQuickstart.ino"
#else
  #include "../examples/HardwareBringUp/HardwareBringUp.ino"
#endif
