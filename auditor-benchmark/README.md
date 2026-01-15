### Auditor Benchmarks

This code provides an implementation of the Robust Protocol found in Computing Inverses over a  Shared Secret Modulus: https://www.iacr.org/archive/eurocrypt2000/1807/18070191-new.pdf

#### Requirements

- Number Theory Library (NTL)
- GMP
- Ninja 
- Meson

#### Build Instructions

1. Navigate the top level source directory of the project

2. Create a build directory with meson

`$ meson setup build -Dbuildtype=debug`

3. Navigate to the build directory and run:

`$ cd build`

`$ meson compile`

#### Running the tests

This implementation uses Catch2 to run the Robust Protocol. You do not need to install Catch2.

In order to run the tests, go to the build directory and run

`$ ./test/tests`

You can also run specific benchmark tests with.

`$ ./test/tests [benchmark]`

All tests can be found in the source directory 

`/test/tests.cpp`
