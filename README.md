# Arithmetic

A proof-of-concept for parallelizing big number addition/subtraction.

### Dependencies

- [GMP](https://gmplib.org/), compiled with the C++ `gmpxx` bindings
- [oneTBB](https://github.com/oneapi-src/oneTBB)
- [CppUnit](https://freedesktop.org/wiki/Software/cppunit/)

The default installation methods for all the above work fine for this PoC. The headers should end up somewhere in the usual include paths.

### Running the unit tests

```sh
make test
```

### Running the benchmarks

```sh
make bench
```

Times serial vs. parallel (TBB-backed) vs. GMP addition across a range of limb counts and limb widths (`uint8_t`/`uint32_t`/`uint64_t`), plus a separate comparison of the underlying parallel prefix scan against `std::inclusive_scan`.
