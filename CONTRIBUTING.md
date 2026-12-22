# Contributing to GAK

Thank you for your interest in GAK. Bug reports, questions, new example
problems and fixes are all welcome.

## Reporting a problem or asking a question

Open an issue at <https://github.com/DonaldMolaro/GAK/issues>. For a bug,
include:

- the command you ran, including `--seed`, so the run can be repeated exactly;
- the output you got and the output you expected;
- your platform, compiler and standard library (for example, Fedora with
  GCC and libstdc++, or macOS with Apple Clang and libc++).

## Proposing a change

1. Fork the repository and create a branch from `main`.
2. Make your change, with tests (see below).
3. Run `make test` from the repository root. It must pass.
4. Open a pull request that explains what the change does and why.

New example problems are a good first contribution.
[docs/WRITING_EXAMPLES.md](docs/WRITING_EXAMPLES.md) explains how to write
one and wire it into the example runner and tests.

## Rules every change must follow

GAK guarantees that a seeded run gives byte-identical output on every
supported compiler and standard library. A change that breaks this cannot be
merged. In particular:

- **Random numbers.** Draw every random number through the helpers in
  `src/random.hh`. Do not use `<random>` distributions or `std::shuffle`
  directly, because their results differ between standard libraries.
- **Sorting.** Use stable sorts wherever equal keys can occur.
- **Floating point.** Keep floating-point sums in a fixed order. Do not add
  `-ffast-math` or remove `-ffp-contract=off`.
- **Performance changes** must leave every seeded output unchanged. Compare
  the output of the example modes before and after your change. If a change
  is meant to alter results, say so in the pull request and explain why.

Also:

- The library targets C++14 and uses only the standard library.
- Add or update tests in `tests/` (library) or `examples/test_main.cc`
  (examples) for any behaviour you change.
- Update the documentation in `README.md` or `docs/` when you change
  user-visible behaviour.

## Support

GAK is maintained by one person in their spare time. Issues and pull
requests are usually answered within a couple of weeks. There is no paid
support.

## License

By contributing, you agree that your contributions are licensed under the
[MIT License](LICENSE).
