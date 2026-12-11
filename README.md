# Zang

Zang is an experimental programming language intended to grow into a self-hosted language and, eventually, a platform for Android applications, backend services, and database-driven software.

## Current development status

- Current development line: **0.3.0-dev**
- Implementation language: C (bootstrap implementation)
- Source extension: `.zng`
- Current execution model: tree-walk interpreter
- Self-hosting: planned; not yet implemented

Do not confuse recognized lexer tokens with implemented language features. The current parser supports variable declarations (`keep`, `gKeep`), assignments, `say(...)`, literals, interpolation, arithmetic, comparisons, and Boolean logic. Functions, control flow, arrays, objects, and a Zang-written compiler are not implemented yet.

## Build

Requires a C compiler and `make`.

```sh
make
```

## Run a program

```sh
./zang examples/hello.zng
```

## Start the interactive shell

```sh
./zang
```

## Run tests

```sh
make test
```

## Self-hosting plan

The C implementation is the bootstrap. We will first grow the language features needed to express a lexer, parser, and compiler. Then we will implement the Zang compiler in Zang, compile it with the bootstrap, and test that the resulting compiler can compile its own source.

## Made with Zang

Built something with Zang? Consider adding this to your project:

**Made with Zang**

Help more developers discover the language!
